#include <lightwave.hpp>

namespace lightwave {

class ImageTexture : public Texture {
    enum class BorderMode {
        Clamp,
        Repeat,
    };

    enum class FilterMode {
        Nearest,
        Bilinear,
    };

    ref<Image> m_image;
    float m_exposure;
    BorderMode m_border;
    FilterMode m_filter;

public:
    ImageTexture(const Properties &properties) {
        if (properties.has("filename")) {
            m_image = std::make_shared<Image>(properties);
        } else {
            m_image = properties.getChild<Image>();
        }
        m_exposure = properties.get<float>("exposure", 1);

        // clang-format off
        m_border = properties.getEnum<BorderMode>("border", BorderMode::Repeat, {
            { "clamp", BorderMode::Clamp },
            { "repeat", BorderMode::Repeat },
        });

        m_filter = properties.getEnum<FilterMode>("filter", FilterMode::Bilinear, {
            { "nearest", FilterMode::Nearest },
            { "bilinear", FilterMode::Bilinear },
        });
        // clang-format on
    }

    Color evaluate(const Point2 &uv) const override {

        //Handling border management modes
        Point2 borderAdjustedUV;
        // Clamps the values between 0 and 1
        if (m_border == BorderMode::Clamp) {
            borderAdjustedUV.x() = clamp(uv.x(), 0.0f, 1.0f);
            borderAdjustedUV.y() = clamp(uv.y(), 0.0f, 1.0f);
        } 
        // Subtracting the floored value from it gets its exact value between [0,1]^2
        // 1.3 -> 1.3-1 = 0.3
        // -4.7 -> -4.7 -(-5) = 0.3
        else if (m_border == BorderMode::Repeat) {
            // borderAdjustedUV.x() = fmod(uv.x(), 1);
            // borderAdjustedUV.y() = fmod(uv.y(), 1);
            borderAdjustedUV.x() = uv.x()- floor(uv.x());
            borderAdjustedUV.y() = uv.y()- floor(uv.y());

        }

        // Map the texture coordinates to texture image resolution
        const Point2i resolution = m_image->resolution();
        float x = borderAdjustedUV.x() * (resolution.x() - 1);
        // The uv coordinate assumes v in up direction but the pixel values have y in down direction
        // So for y coordinate we take complement to choose correct pixel values.
        float y = (1-borderAdjustedUV.y()) * (resolution.y() - 1);

        // Nearest-neighbor sampling
        if (m_filter == FilterMode::Nearest) {
            // rounding off the coordinates to mearest pixel values
            int pixel_x = round(x);
            int pixel_y = round(y);
            return m_image->get(Point2i(pixel_x, pixel_y)) * m_exposure;

        // Bilinear interpolation
        } 
        else if (m_filter == FilterMode::Bilinear) {
            int x0 = floor(x);
            int y0 = floor(y);

            // in case the value lie exactly on the border then we will have x0 and y0 as height and width 
            // In that case addition of 1 will cause overflow
            int x1 = min(x0 + 1, resolution.x()-1);
            int y1 = min(y0 + 1, resolution.y()-1);

            // Get pixel valuesfor interpolation
            Color p00 = m_image->get(Point2i(x0, y0));
            Color p10 = m_image->get(Point2i(x1, y0));
            Color p01 = m_image->get(Point2i(x0, y1));
            Color p11 = m_image->get(Point2i(x1, y1));

            // Get the offset
            float tx = x- x0;
            float ty = y- y0;

            // Linear interpolation between left and right
            Color p0 = (1-tx) * p00 + tx * p10;
            Color p1 = (1-tx) * p01 + tx * p11;
             

            // Interpolate vertically
            Color p = (1-ty) * p0 + ty * p1;
            return p * m_exposure;
        }

        return Color(0.0f); 
    }

    std::string toString() const override {
        return tfm::format(
            "ImageTexture[\n"
            "  image = %s,\n"
            "  exposure = %f,\n"
            "]",
            indent(m_image),
            m_exposure);
    }
};

} // namespace lightwave

REGISTER_TEXTURE(ImageTexture, "image")
