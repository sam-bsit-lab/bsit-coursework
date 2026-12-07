//-----------------------------------------------
// Samuel Nuncio
// CMPS 2143 - Object-Oriented Programming
// Purpose: Own an RGB pixel grid and load, save, and grayscale images.
//------------------------------------------------

#include "Image.h"
#include "stb_image.h"
#include "stb_image_write.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <stdexcept>

/*
Description:    Creates a rectangular grid of black pixels.
Parameters:     The requested width and height, both greater than zero.
Returns:        A constructed Image, or throws invalid_argument for bad sizes.
*/
Image::Image(int width, int height)
{
    if (width < 1 || height < 1)
        throw std::invalid_argument("image dimensions must be positive: " +
            std::to_string(width) + " x " + std::to_string(height));
    pixels_.assign(height, std::vector<Pixel>(width));
}

/*
Description:    Reads an image into RGB pixels and automatically frees the C buffer.
Parameters:     The input image filename.
Returns:        The loaded Image, or throws runtime_error if reading fails.
*/
Image Image::load(const std::string& filename)
{
    int width = 0, height = 0, channels = 0;
    std::unique_ptr<unsigned char, decltype(&stbi_image_free)> data(
        stbi_load(filename.c_str(), &width, &height, &channels, 3),
        &stbi_image_free);
    if (!data)
        throw std::runtime_error("cannot read image '" + filename + "'");

    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            const std::size_t index = (static_cast<std::size_t>(row) * width + col) * 3;
            image.pixels_[row][col] = {data.get()[index], data.get()[index + 1],
                                     data.get()[index + 2]};
        }
    }
    return image;
}

/*
Description:    Clamps RGB channels and writes the image in the requested format.
Parameters:     The output filename and JPEG quality from 1 through 100.
Returns:        Nothing, but saves the image or throws if saving fails.
*/
void Image::save(const std::string& filename, int jpegQuality) const
{
    const int w = width(), h = height();
    if (w < 1 || h < 1)
        throw std::runtime_error("cannot save an empty image: '" + filename + "'");
    const std::size_t stride = static_cast<std::size_t>(w) * 3;
    std::vector<unsigned char> data(stride * h);
    for (int row = 0; row < h; ++row) {
        for (int col = 0; col < w; ++col) {
            const Pixel& pixel = pixels_[row][col];
            const std::size_t index = static_cast<std::size_t>(row) * stride + col * 3;
            data[index] = static_cast<unsigned char>(std::clamp(pixel.r, 0, 255));
            data[index + 1] = static_cast<unsigned char>(std::clamp(pixel.g, 0, 255));
            data[index + 2] = static_cast<unsigned char>(std::clamp(pixel.b, 0, 255));
        }
    }
    const auto dot = filename.find_last_of('.');
    std::string extension = dot == std::string::npos ? "" : filename.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    int saved = 0;
    if (extension == ".jpg" || extension == ".jpeg") {
        if (jpegQuality < 1 || jpegQuality > 100)
            throw std::invalid_argument("JPEG quality must be in [1, 100]");
        saved = stbi_write_jpg(filename.c_str(), w, h, 3, data.data(), jpegQuality);
    } else if (extension == ".bmp") {
        saved = stbi_write_bmp(filename.c_str(), w, h, 3, data.data());
    } else {
        saved = stbi_write_png(filename.c_str(), w, h, 3, data.data(), w * 3);
    }
    if (!saved)
        throw std::runtime_error("cannot write image '" + filename + "'");
}

// Return dimensions computed from the grid, including an empty grid.
int Image::width() const
{
    return pixels_.empty() ? 0 : static_cast<int>(pixels_[0].size());
}

int Image::height() const
{
    return static_cast<int>(pixels_.size());
}

// Return a pixel after checking its row and column.
Pixel& Image::at(int row, int col)
{
    if (row < 0 || row >= height() || col < 0 || col >= width())
        throw std::out_of_range("pixel (" + std::to_string(row) + ", " +
            std::to_string(col) + ") is outside image bounds");
    return pixels_.at(row).at(col);
}

// Return read-only access with the same bounds checks.
const Pixel& Image::at(int row, int col) const
{
    if (row < 0 || row >= height() || col < 0 || col >= width())
        throw std::out_of_range("pixel (" + std::to_string(row) + ", " +
            std::to_string(col) + ") is outside image bounds");
    return pixels_.at(row).at(col);
}

// Expose the grid for later filters; const Images keep read-only access.
Grid& Image::pixels() { return pixels_; }
const Grid& Image::pixels() const { return pixels_; }

/*
Description:    Converts every pixel using the required weighted luminance formula.
Parameters:     Uses the pixel grid belonging to this Image.
Returns:        Nothing, but replaces RGB channels with the same gray value.
*/
void Image::toGrayscale()
{
    for (auto& row : pixels_) {
        for (Pixel& pixel : row) {
            // Evaluate the required formula with the same rounding as HuldaBW.png.
            int gray = static_cast<int>(std::fma(0.114, pixel.b,
                std::fma(0.299, pixel.r, 0.587 * pixel.g)));
            pixel.r = pixel.g = pixel.b = gray;
        }
    }
}

// Write a short image summary and return the stream for chained output.
std::ostream& operator<<(std::ostream& os, const Image& image)
{
    return os << "Image(" << image.width() << " x " << image.height() << ")";
}
