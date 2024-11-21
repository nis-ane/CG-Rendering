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

        // Map the texture coordinates to pixel space
        // [0,1] is mapped to [res.x, res.y]. For hamster [23, 25]
        const Point2i resolution = m_image->resolution();
        float x = uv.x() * (resolution.x());
        float y = (1-uv.y()) * (resolution.y());  // Flip V-axis as y axes in image is downward

        // Nearest-neighbor sampling
        if (m_filter == FilterMode::Nearest) {
            // Pixel 0 is at 0.5 in uv space.
            // For nearest neighbour we want values from [0,1] to be mapped to Pixel 0 which mid way between 0 and 1
            // Even x = 0.9 is expected to be assigned to pixel 0.
            // So Flooring operation finds nearest neighbour.
            int texel_x = floor(x);
            int texel_y = floor(y);

            // Apply clamp border handling to the texel coordinates 
            if (m_border == BorderMode::Clamp) {
                // Since now we are in discrete space the values of texel goes from (0 to res-1)
                // Hence we clamp between [0, res-1]
                texel_x = clamp(texel_x, 0, resolution.x()-1);
                texel_y = clamp(texel_y, 0, resolution.y()-1);
            } 
            // Apply repeat border handling to the texel coordinates 
            else if (m_border == BorderMode::Repeat) {
                // For repeat we need to carry out modular operation
                // However in cpp mod for negative value returns negative.
                // For example -10 % 3 = -1. 
                // So we need to add resolution to remainder and carry out mod again
                // -10 % 3 = -1  ->  -1+3 -> 2 -> 2 % 3 = 2
                texel_x = (texel_x % resolution.x() + resolution.x()) % resolution.x();
                texel_y = (texel_y % resolution.y() + resolution.y()) % resolution.y();
            }
            return m_image->get(Point2i(texel_x, texel_y)) * m_exposure;
        } 

        // Bilinear interpolation
        else if (m_filter == FilterMode::Bilinear) {
            // As mentioned the pixel 0 coordinates lies at 0.5
            // Hence we need to handle the offset of 0.5. For rangle of [0.5, 1.5] we are to consider pixels 0 and 1.
            // Example 1.3 -> The pixels to be considered for interpolation are 0 and 1. 
            // So (1.3-0.5) -> 0.8 -> floor -> x0=0 and x1 = 1.  X value of 1.3 is 0.8 away from pixel 0 and 0.2 away from pixel 1.
            int x0 = floor(x-0.5);
            int y0 = floor(y-0.5); 

            int x1 = x0 + 1;
            int y1 = y0 + 1;

            // Get the offset
            float tx = (x-0.5) -x0;
            float ty = (y-0.5) -y0;

            // Apply clamp  border handling to the pixel coordinates
            if (m_border == BorderMode::Clamp) {
                // Now we need to apply border consition for all 4 neighbour texels.
                x0 = clamp(x0, 0, resolution.x() - 1);
                y0 = clamp(y0, 0, resolution.y() - 1);

                x1 = clamp(x1, 0, resolution.x() - 1);
                y1 = clamp(y1, 0, resolution.y() - 1);
            } 

            // Apply repeat  border handling to the texel coordinates
            else if (m_border == BorderMode::Repeat) {
                // Now we need to apply border consition for all 4 neighbour texels.
                x0 = ((x0 % resolution.x()) + resolution.x()) % resolution.x();
                y0 = ((y0 % resolution.y()) + resolution.y()) % resolution.y();

                x1 = ((x1 % resolution.x()) + resolution.x()) % resolution.x();
                y1 = ((y1 % resolution.y()) + resolution.y()) % resolution.y();
            }

            // Get texel values for interpolation
            Color p00 = m_image->get(Point2i(x0, y0));
            Color p10 = m_image->get(Point2i(x1, y0));
            Color p01 = m_image->get(Point2i(x0, y1));
            Color p11 = m_image->get(Point2i(x1, y1));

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
