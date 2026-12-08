#include "gif-lib/shared/gif_lib.h"
#include <string>
#include <vector>
#include <sstream>

#include "UnityEngine/Color32.hpp"
#include "UnityEngine/TextureWrapMode.hpp"
#include "UnityEngine/FilterMode.hpp"
#include "AllFrameResult.hpp"

using namespace UnityEngine;
// raw PVRTC bytes for Unity
struct TextureColor {
    uint8_t Red;
    uint8_t Green;
    uint8_t Blue;
    uint8_t Transparency;
};

struct Gif
{
    Gif(std::string& text) : datastream(&this->data), data(text){};
    Gif(std::span<uint8_t> const vec) : datastream(&this->data), data(reinterpret_cast<std::span<char> const &>(vec)){};
    Gif(std::span<char> const vec) : datastream(&this->data), data(vec){};
    Gif(Array<char>* array) : datastream(&this->data), data(array){};
    Gif(Array<uint8_t>* array) : Gif(reinterpret_cast<Array<char>*>(array)){};

    /// @brief on destruction we need to actually close the gif file otherwise we are leaking memory
    ~Gif()
    {
        int error = 0;
        DGifCloseFile(gif, &error);
    }
    
    /// @brief parse given data, pretty much always ran directly after construction
    /// @return error code
    int Parse()
    {
        int error = 0;
        /// open Gif file, first arg is anything you wanna pass (for us it's the this instance), second arg is a static function pointer that takes the args that Gif::read takes
        gif = DGifOpen(this, &Gif::read, &error);

        /// 0 means success! keep that in mind
        return error;
    }

    /// @brief "slurp" decompress all the data
    /// @return slurp error 1 for GIF_OK 0 for GIF_ERROR
    int Slurp()
    {
        return DGifSlurp(gif);
    }

    /// @brief static function that reads the data from the datastream
    /// @param pGifHandle the gif file
    /// @param dest the buffer to push to
    /// @param toRead the amount of bytes expected to be read into the buffer
    static int read(GifFileType* pGifHandle, GifByteType* dest, int toRead)
    {
        /// gifhandle->UserData is the first argument passed to DGifOpen where we passed the this pointer
        Gif& dataWrapper = *(Gif*)pGifHandle->UserData;
        return dataWrapper.datastream.readsome(reinterpret_cast<char*>(dest), toRead);
    }
    
    /// @brief gets the frame @ idx
    /// @return texture2d or nullptr on fail
    Texture2D* get_frame(int idx)
    {
        if (!gif || idx > get_length()) return nullptr;

        GifColorType* color;
        SavedImage* frame;
        ExtensionBlock* ext = 0;
        GifImageDesc* frameInfo;
        ColorMapObject* colorMap;
        int x, y, j, loc;

        frame = &(gif->SavedImages[idx]);

        frameInfo = &(frame->ImageDesc);

        if (frameInfo->ColorMap)
        {
            colorMap = frameInfo->ColorMap;
        }
        else
        {
            colorMap = gif->SColorMap;
        }

        for (j = 0; j < frame->ExtensionBlockCount; ++j)
        {
            if (frame->ExtensionBlocks[j].Function == GRAPHICS_EXT_FUNC_CODE)
            {
                ext = &(frame->ExtensionBlocks[j]);
                break;
            }
        }
        
        // gif->SWidth is not neccesarily the same as FrameInfo->Width due to a frame possibly describing a smaller block of pixels than the entire gif size
        int width = get_width();
        int height = get_height();
        auto texture = Texture2D::New_ctor(width, height);
        // This is the same size as the entire size of the gif :)
        ::ArrayW<Color32> pixelData = texture->GetPixels32();
        
        // offset into the entire image, might need to also have it's y value flipped? need to test
        long pixelDataOffset = frameInfo->Top * width + frameInfo->Left;
        // it's easier to understand iteration from 0 -> value, than it is to understand value -> value
        for (y = 0; y < frameInfo->Height; ++y)
        {
            for (x = 0; x < frameInfo->Width; ++x)
            {
                loc = y * frameInfo->Width + x;
                
                // for now we just use this method to determine where to draw on the image, we will probably come across a better way though
                long locWithinFrame = (frameInfo->Height - y - 1) * frameInfo->Width + x + pixelDataOffset;

                if (frame->RasterBits[loc] == ext->Bytes[3] && ext->Bytes[0])
                {
                    pixelData[locWithinFrame] = Color32(0, 0xff, 0xff, 0xff, 0);
                } else {
                    color = &colorMap->Colors[frame->RasterBits[loc]];
                    pixelData[locWithinFrame] = Color32(0, color->Red, color->Green, color->Blue, 0xff);
                }
                
            }
        }

        texture->SetAllPixels32(pixelData, 0);
        texture->Apply(false, true);
        return texture;
    }
    
    // Stolen from Nya: https://github.com/FrozenAlex/Nya-utils :lovege:
    /// @brief gets the frame @ idx
    /// @return texture2d or nullptr on fail
    AllFramesResult get_all_frames(int maxFrames = 24) {
        // Not sure if it helps but everything works
        const char * GifVersion = DGifGetGifVersion(gif);
        int length = get_length();
        if (!gif || length == 0) return {
            nullptr, nullptr
        };

        int width = get_width();
        int height = get_height();
        if (width <= 0 || height <= 0) return {
            nullptr, nullptr
        };

        int step = (maxFrames > 0 && length > maxFrames) ? ((length + maxFrames - 1) / maxFrames) : 1;
        int outCount = (length + step - 1) / step;
        
        ::ArrayW<UnityEngine::Texture2D*> frames = ArrayW<UnityEngine::Texture2D*>(outCount);
        ArrayW<float> timings = ArrayW<float>(outCount);

        // Persist data from the previous frame
        GifColorType* color;
        SavedImage* frame;
        ExtensionBlock* ext = nullptr;
        GifImageDesc* frameInfo;
        ColorMapObject* colorMap;
        // Graphic control ext block
        GraphicsControlBlock GCB{};
        int GCBResult = GIF_ERROR;
        ::ArrayW<Color32> pixelData = ::ArrayW<Color32>(width * height);
        long totalPixels = static_cast<long>(width) * static_cast<long>(height);
        int outIdx = 0;
        float accumDelay = 0.0f;

        for (int idx = 0; idx < length; idx++) {
            int x, y, j, loc;

            frame = &(gif->SavedImages[idx]);
            frameInfo = &(frame->ImageDesc);
            if (frameInfo->ColorMap) {
                colorMap = frameInfo->ColorMap;
            } else {
                colorMap = gif->SColorMap;
            }
            ext = nullptr;
            for (j = 0; j < frame->ExtensionBlockCount; ++j) {
                if (frame->ExtensionBlocks[j].Function == GRAPHICS_EXT_FUNC_CODE) {
                    ext = &(frame->ExtensionBlocks[j]);
                    break;
                }
            }

            // Get additional info about the frame
            GCB.DelayTime = 10;
            GCB.TransparentColor = -1;
            GCB.DisposalMode = 0;
            if (ext != nullptr) {
                GCBResult = DGifExtensionToGCB(ext->ByteCount, (const GifByteType*)ext->Bytes, &GCB);
            }

            // offset into the entire image
            long flippedFrameTop = height - frameInfo->Top - frameInfo->Height;
            long pixelDataOffset = flippedFrameTop * width + frameInfo->Left;
            if (colorMap && frame->RasterBits) {
                for (y = 0; y < frameInfo->Height; ++y) {
                    for (x = 0; x < frameInfo->Width; ++x) {
                        loc = (frameInfo->Height - y - 1) * frameInfo->Width + x;
                        long locWithinFrame = x + pixelDataOffset;
                        if (locWithinFrame < 0 || locWithinFrame >= totalPixels) continue;

                        if (GCB.TransparentColor >= 0 && ext != nullptr && frame->RasterBits[loc] == ext->Bytes[3] && ext->Bytes[0]) {
                            if (GCB.DisposalMode == 2) {
                                pixelData[locWithinFrame] = Color32(0, 0xff, 0xff, 0xff, 0);
                            }
                        } else {
                            color = &colorMap->Colors[frame->RasterBits[loc]];
                            pixelData[locWithinFrame] = Color32(0, color->Red, color->Green, color->Blue, 0xff);
                        }
                    }
                    pixelDataOffset = pixelDataOffset + width;
                }
            }

            accumDelay += static_cast<float>(GCB.DelayTime > 0 ? GCB.DelayTime : 10);

            if ((idx % step == 0) && outIdx < outCount) {
                UnityEngine::Texture2D* texture = UnityEngine::Texture2D::New_ctor(width, height, UnityEngine::TextureFormat::RGBA32, false);
                texture->set_wrapMode(TextureWrapMode::Clamp);
                texture->SetAllPixels32(pixelData, 0);
                texture->Apply(false, true);

                frames[outIdx] = texture;
                timings[outIdx] = accumDelay;
                accumDelay = 0.0f;
                outIdx++;
            } else if (outIdx > 0 && idx == length - 1) {
                timings[outIdx - 1] += accumDelay;
                accumDelay = 0.0f;
            }
        };
        return {
            frames, timings
        };
    }
    

    int get_width() { return gif ? gif->SWidth : 0; };
    int get_height() { return gif ? gif->SHeight : 0; };
    int get_length() { return gif ? gif->ImageCount : 0; };

public:
    GifFileType* gif = nullptr;

private:
    // wrapper type to wrap any datatype for use within a stream
    template <typename CharT, typename TraitsT = std::char_traits<CharT>>
    class vectorwrapbuf : public std::basic_streambuf<CharT, TraitsT> {
    public:
        vectorwrapbuf(std::string& text) {
            this->std::basic_streambuf<CharT, TraitsT>::setg(text.data(), text.data(), text.data() + text.size());
        }

        vectorwrapbuf(std::span<CharT> vec) {
            this->std::basic_streambuf<CharT, TraitsT>::setg(vec.data(), vec.data(), vec.data() + vec.size());
        }

        vectorwrapbuf(Array<CharT>* arr) {
            this->std::basic_streambuf<CharT, TraitsT>::setg(arr->_values, arr->_values, arr->_values + arr->get_Length());
        }
    };

    std::istream datastream;
    vectorwrapbuf<char> data;
};