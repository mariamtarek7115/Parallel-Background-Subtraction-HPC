// ============================================================================
//  image_io.cpp  -  Loading and saving images (the ONLY C++/CLI file)
//  Owner: Mt
//
//  Compiled WITH /clr because it uses System::Drawing to read JPG/PNG files.
//  The per-pixel loops are in a "#pragma unmanaged" block, so they still run
//  as fast native code. Images are read with LockBits (fast), not GetPixel.
// ============================================================================
#include "common.h"

#include <iostream>
#include <new>
#include <msclr/marshal_cppstd.h>

#using <System.dll>
#using <System.Drawing.dll>

// ----------------------------------------------------------------------------
// Native pixel loops (fast)
// ----------------------------------------------------------------------------
#pragma unmanaged

// Converts one 24-bit BGR image (rows 'stride' bytes apart) to gray and writes
// it into slot f of the pixel-major frame array.
static void bgrToGrayPixelMajor(const unsigned char* base, long long stride,
                                int width, int height, int numFrames, int f,
                                unsigned char* dst)
{
    for (int r = 0; r < height; r++)
    {
        const unsigned char* row = base + (long long)r * stride;
        size_t p = (size_t)r * width;
        for (int c = 0; c < width; c++, p++)
        {
            int b = row[3 * c + 0];
            int g = row[3 * c + 1];
            int rr = row[3 * c + 2];
            dst[p * numFrames + f] = (unsigned char)((rr + g + b) / 3);
        }
    }
}

// Writes a gray image into a 24-bit BGR buffer (R = G = B = gray).
static void grayToBgr(const unsigned char* src, int width, int height,
                      unsigned char* base, long long stride)
{
    for (int r = 0; r < height; r++)
    {
        unsigned char* row = base + (long long)r * stride;
        const unsigned char* s = src + (size_t)r * width;
        for (int c = 0; c < width; c++)
        {
            row[3 * c + 0] = s[c];
            row[3 * c + 1] = s[c];
            row[3 * c + 2] = s[c];
        }
    }
}

// Rounds the float background to 0-255 bytes.
static void backgroundToBytes(const float* bg, int n, unsigned char* out)
{
    for (int p = 0; p < n; p++)
    {
        float v = bg[p] + 0.5f;
        if (v < 0.0f)   v = 0.0f;
        if (v > 255.0f) v = 255.0f;
        out[p] = (unsigned char)v;
    }
}

#pragma managed

// ----------------------------------------------------------------------------
// Managed side (file access through .NET)
// ----------------------------------------------------------------------------
using namespace System;
using namespace System::IO;
using namespace System::Drawing;
using namespace System::Drawing::Imaging;
using msclr::interop::marshal_as;

static bool isImageFile(String^ path)
{
    String^ ext = Path::GetExtension(path)->ToLowerInvariant();
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp";
}

bool loadFrames(const std::string& folder, FrameSet& out, int maxFrames)
{
    out = FrameSet();
    try
    {
        String^ dir = marshal_as<String^>(folder);
        if (!Directory::Exists(dir))
        {
            std::cerr << "[ERROR] Input folder not found: " << folder << "\n"
                      << "        (Current folder: "
                      << marshal_as<std::string>(Directory::GetCurrentDirectory()) << ")\n";
            return false;
        }

        // Collect image files, sorted by name (frame_0001, frame_0002, ...)
        Collections::Generic::List<String^>^ files = gcnew Collections::Generic::List<String^>();
        for each (String^ f in Directory::GetFiles(dir))
            if (isImageFile(f)) files->Add(f);
        files->Sort(StringComparer::OrdinalIgnoreCase);

        int M = files->Count;
        if (M == 0)
        {
            std::cerr << "[ERROR] No .jpg/.png/.bmp images in: " << folder << "\n";
            return false;
        }
        if (maxFrames > 0 && maxFrames < M) M = maxFrames;

        for (int f = 0; f < M; f++)
        {
            Bitmap^ bmp = gcnew Bitmap(files[f]);
            try
            {
                if (f == 0)
                {
                    out.width = bmp->Width;
                    out.height = bmp->Height;
                    out.numFrames = M;
                    out.data = new unsigned char[out.totalSize()];
                }
                else if (bmp->Width != out.width || bmp->Height != out.height)
                {
                    std::cerr << "[ERROR] " << marshal_as<std::string>(files[f])
                              << " is " << bmp->Width << "x" << bmp->Height
                              << " but the first frame is " << out.width << "x" << out.height << "\n";
                    freeFrames(out);
                    return false;
                }

                // LockBits converts any source format to 24-bit BGR for us
                BitmapData^ bd = bmp->LockBits(System::Drawing::Rectangle(0, 0, out.width, out.height),
                                               ImageLockMode::ReadOnly,
                                               PixelFormat::Format24bppRgb);
                bgrToGrayPixelMajor((const unsigned char*)bd->Scan0.ToPointer(), bd->Stride,
                                    out.width, out.height, M, f, out.data);
                bmp->UnlockBits(bd);
            }
            finally
            {
                delete bmp;
            }
        }
        return true;
    }
    catch (const std::bad_alloc&)
    {
        std::cerr << "[ERROR] Not enough memory to load " << folder
                  << " (try an x64 build or a smaller dataset)\n";
        freeFrames(out);
        return false;
    }
    catch (Exception^ ex)
    {
        std::cerr << "[ERROR] Loading frames failed: " << marshal_as<std::string>(ex->Message) << "\n";
        freeFrames(out);
        return false;
    }
}

bool saveImage(const unsigned char* img, int width, int height, const std::string& path)
{
    try
    {
        String^ full = Path::GetFullPath(marshal_as<String^>(path));
        String^ dir = Path::GetDirectoryName(full);
        if (!String::IsNullOrEmpty(dir)) Directory::CreateDirectory(dir);

        Bitmap^ bmp = gcnew Bitmap(width, height, PixelFormat::Format24bppRgb);
        try
        {
            BitmapData^ bd = bmp->LockBits(System::Drawing::Rectangle(0, 0, width, height),
                                           ImageLockMode::WriteOnly,
                                           PixelFormat::Format24bppRgb);
            grayToBgr(img, width, height, (unsigned char*)bd->Scan0.ToPointer(), bd->Stride);
            bmp->UnlockBits(bd);
            bmp->Save(full, ImageFormat::Png);
        }
        finally
        {
            delete bmp;
        }
        return true;
    }
    catch (Exception^ ex)
    {
        std::cerr << "[ERROR] Saving " << path << " failed: "
                  << marshal_as<std::string>(ex->Message) << "\n";
        return false;
    }
}

bool saveResults(const std::string& outputFolder, const FrameSet& fs,
                 const float* background, const unsigned char* masks)
{
    if (isNoSave(outputFolder))
    {
        std::cout << "[INFO] Output folder is 'none': results not saved.\n";
        return true;
    }

    const int n = fs.numPixels();
    unsigned char* buf = new unsigned char[n];
    bool ok = true;

    if (background != nullptr)
    {
        backgroundToBytes(background, n, buf);
        ok = saveImage(buf, fs.width, fs.height, joinPath(outputFolder, "background.png")) && ok;
    }

    if (masks != nullptr)
    {
        for (int f = 0; f < fs.numFrames && ok; f++)
        {
            extractFrame(masks, n, fs.numFrames, f, buf);
            ok = saveImage(buf, fs.width, fs.height,
                           joinPath(outputFolder, numberedName("mask_", f + 1, ".png"))) && ok;
        }
    }

    delete[] buf;
    if (ok) std::cout << "[INFO] Results saved to " << outputFolder << "\n";
    return ok;
}
