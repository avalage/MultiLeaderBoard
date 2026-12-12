using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Threading;
using System.Threading.Tasks;
using BeatLeader.APIV2;
using BeatLeader.Models;
using BeatLeader.Utils;

namespace BeatLeader.WebRequests {
    internal delegate Task<HttpResponseMessage?> SendRequestDelegate(HttpRequestMessage request, CancellationToken token);

    internal class WebRequestProcessor<T> : IWebRequest<T>, IIoOperationDescriptor, IDisposable {
        public WebRequestProcessor(
            SendRequestDelegate sendCallback,
            HttpRequestMessage requestMessage,
            WebRequestParams requestParams,
            IWebRequestResponseParser<T>? requestResponseParser,
            CancellationToken token
        ) {
            ValidateHttpMessage(requestMessage);
            _sendCallback = sendCallback;
            _requestMessage = requestMessage;
            RequestParams = requestParams;
            _requestResponseParser = requestResponseParser;

            _cancellationTokenSource = CancellationTokenSource.CreateLinkedTokenSource(token);
            _cancellationToken = _cancellationTokenSource.Token;

            _requestTask = SendWebRequest(sendCallback, _cancellationToken);
            _processTask = ProcessWebRequest(_cancellationToken);
        }

        public T? Result { get; private set; }

        private readonly IWebRequestResponseParser<T>? _requestResponseParser;

        protected async Task<RequestState?> ProcessResponse(
            HttpResponseMessage message,
            CancellationToken token
        ) {
            Headers = message.Content.Headers;
            var contentLength = message.Content.Headers.ContentLength;

            byte[] contentBuffer;
            if (contentLength == 0) {
                contentBuffer = Array.Empty<byte>();
            } else {
                if (token.IsCancellationRequested) return RequestState.Failed;
                contentBuffer = await DownloadContent(message.Content, token);
            }
            if (token.IsCancellationRequested) return RequestState.Failed;
            try {
                if (_requestResponseParser != null) {
                    Result = _requestResponseParser.ParseResponse(contentBuffer);
                }
            } catch (Exception ex) {
                Plugin.Log.Error($"Failed to parse web request response!\n{ex}");
            }
            return RequestState.Finished;
        }

        private async Task<byte[]> DownloadContent(
            HttpContent content,
            CancellationToken token
        ) {
            _treatReceivedProgressAsDownload = true;

            var descriptor = (IIoOperationDescriptor)this;
            var knownLength = content.Headers.ContentLength;
            if (knownLength != null) {
                descriptor.ContentSize = knownLength.Value;
                return await TransferContent(content, descriptor, knownLength.Value, token);
            }

            using var stream = await content.ReadAsStreamAsync();
            using var memoryStream = new MemoryStream();
            await stream.CopyToAsync(memoryStream, 81920, token);
            return memoryStream.ToArray();
        }

        private static async Task<byte[]> TransferContent(
            HttpContent content,
            IIoOperationDescriptor descriptor,
            long totalBytes,
            CancellationToken token
        ) {
            using var stream = await content.ReadAsStreamAsync();
            using var memoryStream = new MemoryStream();
            await StreamUtils.CopyToByBufferAsync(stream, memoryStream, descriptor, totalBytes, token);
            return memoryStream.ToArray();
        }

        

        #region Validation

        private void ValidateHttpMessage(HttpRequestMessage requestMessage) {
            var content = requestMessage.Content;
            if (content is null) return;
            requestMessage.Content = new HttpContentWithProgress(content, this);
        }

        #endregion

        #region Request Progress

        public float DownloadProgress => _downloadProgress;
        public float OverallProgress => (UploadProgress + DownloadProgress) / 2;

        private bool _treatReceivedProgressAsDownload;
        private float _downloadProgress;

        protected void OnProgressChanged(float progress) {
            if (_treatReceivedProgressAsDownload) {
                _downloadProgress = progress;
            } else {
                UploadProgress = progress;
            }
        }

        protected long AdjustBufferSize(long size) {
            if (_treatReceivedProgressAsDownload) {
                return (long)(size / RequestParams.DownloadTrackingPrecision);
            } else {
                return (long)(size / RequestParams.UploadTrackingPrecision);
            }
        }

        public float UploadProgress {
            get => _uploadProgress;
            private set {
                _uploadProgress = value;
                InvokeProgressEvent();
            }
        }

        private float _uploadProgress;

        #endregion

        #region Request State

        public RequestState RequestState {
            get => _requestState;
            protected set {
                _requestState = value;
                InvokeStateEvent();
            }
        }

        public HttpStatusCode RequestStatusCode { get; private set; }
        public string? FailReason { get; private set; }

        private RequestState _requestState = RequestState.Uninitialized;

        public async Task<IWebRequest<T>> Join() {
            await _processTask;
            return this;
        }

        public void Cancel() {
            _cancellationTokenSource.Cancel();
        }

        public int RetryAttempt = 0;

        #endregion

        #region Request Events

        public event WebRequestStateChangedDelegate<IWebRequest<T>>? StateChangedEvent;
        public event WebRequestProgressChangedDelegate<IWebRequest<T>>? ProgressChangedEvent;

        private void InvokeStateEvent() {
            var handlers = StateChangedEvent;
            if (handlers == null) return;

            foreach (WebRequestStateChangedDelegate<IWebRequest<T>> handler in handlers.GetInvocationList()) {
                try {
                    handler(this, RequestState, FailReason);
                } catch (Exception ex) {
                    Plugin.Log.Error($"[Request({_requestTask.GetHashCode()})] State handler exception: {ex}");
                }
            }
        }

        private void InvokeProgressEvent() {
            ProgressChangedEvent?.Invoke(this, DownloadProgress, UploadProgress, OverallProgress);
        }

        #endregion

        #region SendWebRequest

        private async Task<HttpResponseMessage?> SendWebRequest(SendRequestDelegate sendCallback, CancellationToken token) {
            var timeout = RequestParams.TimeoutSeconds;
            using var timeoutTokenSource = GetTimeoutTokenSource(TimeSpan.FromSeconds(timeout), token);
            var linkedToken = timeoutTokenSource?.Token ?? token;
            try {
                return await sendCallback(_requestMessage, linkedToken);
            } catch (OperationCanceledException) when (!token.IsCancellationRequested) {
                throw new TimeoutException($"The request has failed after {timeout}s");
            } catch (WebException ex) when (
                !token.IsCancellationRequested &&
                ex.Status == WebExceptionStatus.RequestCanceled
            ) {
                throw new TimeoutException($"The request has failed after {timeout}s");
            }
        }

        private static CancellationTokenSource? GetTimeoutTokenSource(TimeSpan timeout, CancellationToken cancellationToken) {
            if (timeout == Timeout.InfiniteTimeSpan) return null;
            var cts = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
            cts.CancelAfter(timeout);
            return cts;
        }

        #endregion

        #region ProcessWebRequest

        protected WebRequestParams RequestParams { get; }

        private Task<HttpResponseMessage?> _requestTask;
        private HttpRequestMessage _requestMessage;
        private readonly SendRequestDelegate _sendCallback;
        private readonly Task _processTask;
        
        private readonly CancellationToken _cancellationToken;
        private readonly CancellationTokenSource _cancellationTokenSource;

        private int EffectiveRetryCount => RequestParams.RetryCount > 0
            ? RequestParams.RetryCount
            : (_requestMessage.Method == HttpMethod.Get ? 2 : 0);

        private static bool IsTransientNetworkException(Exception ex, CancellationToken token) {
            if (token.IsCancellationRequested) return false;
            if (ex is TaskCanceledException or OperationCanceledException) return false;
            if (ex is TimeoutException or HttpRequestException or WebException or IOException) return true;
            return ex.InnerException != null && IsTransientNetworkException(ex.InnerException, token);
        }

        private static bool TryCloneRequestMessage(HttpRequestMessage source, out HttpRequestMessage? clone) {
            clone = null;
            if (source.Content != null && source.Content is not ByteArrayContent and not StringContent) {
                return false;
            }

            var next = new HttpRequestMessage(source.Method, source.RequestUri) {
                Version = source.Version
            };
            foreach (var header in source.Headers) {
                next.Headers.TryAddWithoutValidation(header.Key, header.Value);
            }
            if (source.Content != null) {
                var bytes = source.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult();
                var nextContent = new ByteArrayContent(bytes);
                foreach (var header in source.Content.Headers) {
                    nextContent.Headers.TryAddWithoutValidation(header.Key, header.Value);
                }
                next.Content = nextContent;
            }
            clone = next;
            return true;
        }

        private async Task ProcessWebRequest(CancellationToken token) {
            HttpResponseMessage? result = null;
            var retrying = false;
            try {
                Plugin.Log.Debug($"[Request({_requestTask.GetHashCode()})]: {_requestMessage.RequestUri}");

                RequestState = RequestState.Started;
                result = await _requestTask;
                if (_requestTask.IsFaulted || result is null) {
                    if (RetryAttempt < EffectiveRetryCount && TryCloneRequestMessage(_requestMessage, out var retryMsg) && retryMsg != null) {
                        retrying = true;
                        await Retry(retryMsg);
                        return;
                    } else {
                        throw _requestTask.Exception ?? new Exception("Request task faulted for unknown reason");
                    }
                }

                UploadProgress = 1;
                RequestStatusCode = result.StatusCode;
                if (result.IsSuccessStatusCode) {
                    var newState = await ProcessResponse(result, token);

                    RequestState = newState ?? RequestState.Finished;

                    Plugin.Log.Debug($"[Request({_requestTask.GetHashCode()})] Status code: {RequestStatusCode}");
                } else {
                    retrying = await ProcessFailure(result, null);
                }
            } catch (Exception ex) {
                retrying = await ProcessFailure(null, ex);
            } finally {
                result?.Dispose();   // important
                if (!retrying) {
                    _requestMessage.Dispose();
                }
            }

            if (!retrying) {
                Dispose();
            }
        }

        private async Task<bool> ProcessFailure(HttpResponseMessage? httpResponse, Exception? ex) {
            if (ex != null) {
                if (IsTransientNetworkException(ex, _cancellationToken) &&
                    RetryAttempt < EffectiveRetryCount &&
                    TryCloneRequestMessage(_requestMessage, out var retryMsg) &&
                    retryMsg != null) {
                    Plugin.Log.Debug($"[Request({_requestTask.GetHashCode()})] Transient failure ({ex.GetType().Name}), retrying ({RetryAttempt + 1}/{EffectiveRetryCount})...");
                    await Retry(retryMsg);
                    return true;
                }

                RequestState = RequestState.Failed;
                if (ex is TaskCanceledException) {
                    FailReason = "Request cancelled";
                    Plugin.Log.Debug($"[Request({_requestTask.GetHashCode()})] Cancelled");
                } else {
                    FailReason = FormatFailReason(ex);
                    Plugin.Log.Info($"[Request({_requestTask.GetHashCode()})] Exception: {ex}");
                }
            } else if (httpResponse != null) {
                NetworkingUtils.GetRequestFailReason(httpResponse, out string failReason, out bool shouldRetry);

                if (shouldRetry &&
                    RetryAttempt < EffectiveRetryCount &&
                    TryCloneRequestMessage(_requestMessage, out var retryMsg) &&
                    retryMsg != null) {
                    await Retry(retryMsg);
                    return true;
                } else {
                    RequestState = RequestState.Failed;
                    FailReason = failReason;
                    Plugin.Log.Info($"[Request({_requestTask.GetHashCode()})] Fail reason: {failReason}");
                }
            }
            return false;
        }

        private static string FormatFailReason(Exception ex) {
            return WebRequestFailReasonFormatter.Format(ex);
        }

        private async Task Retry(HttpRequestMessage nextRequestMessage) {
            RetryAttempt++;
            _requestMessage.Dispose();
            _requestMessage = nextRequestMessage;

            try {
                await Task.Delay(500 * RetryAttempt, _cancellationToken);
            } catch (TaskCanceledException) {
                _requestMessage.Dispose();
                RequestState = RequestState.Failed;
                FailReason = "Request cancelled";
                Dispose();
                return;
            }

            _requestTask = SendWebRequest(_sendCallback, _cancellationToken);
            await ProcessWebRequest(_cancellationToken);
        }

        #endregion

        #region IO Buffer

        private static readonly List<byte[]> bufferPool = new();

        byte[] IIoOperationDescriptor.Buffer {
            get => _buffer ?? throw new InvalidOperationException("Unable to access buffer");
        }

        long IIoOperationDescriptor.ContentSize {
            set => ReloadBuffer(value);
        }

        public HttpContentHeaders? Headers { get; private set; }

        private byte[]? _buffer;

        private void ReloadBuffer(long size) {
            ReleaseBufferIfNeeded();
            size = AdjustBufferSize(size);
            var buffer = bufferPool.FirstOrDefault(x => x.LongLength >= size);
            if (buffer is not null) {
                bufferPool.Remove(buffer);
            } else {
                buffer = new byte[size];
            }
            _buffer = buffer;
        }

        private void ReleaseBufferIfNeeded() {
            if (_buffer is null) return;
            bufferPool.Add(_buffer);
            _buffer = null;
        }

        public void Dispose() => ReleaseBufferIfNeeded();

        #endregion

        #region IO Progress

        void IIoOperationDescriptor.OnProgressChanged(long bytesRead, long totalBytes) {
            var progress = bytesRead / (float)totalBytes;
            OnProgressChanged(progress);
        }

        #endregion
    }
}
