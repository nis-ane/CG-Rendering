#include <lightwave.hpp>

namespace lightwave {

class CheckerboardTexture : public Texture {
    Color color0;
    Color color1;
    Vector2 scale;

public:
    CheckerboardTexture(const Properties &properties) {
        color0 = properties.get<Color>("color0", Color(0));
        color1 = properties.get<Color>("color1", Color(1));
        scale = properties.get<Vector2>("scale");
    }

    Color evaluate(const Point2 &uv) const override { 
        // Scale the texture coordinates ususally from [0,1] to scaled values
        Point2 scaled_coordinate = Point2(scale * Vector2(uv));

        // For checkerboard pattern
        // if mod of both y coordinate and x coordinates are same we return with first colour
        // else with another color
        if (((floor(fmod(scaled_coordinate.x(), 2)) ==0) && (floor(fmod(scaled_coordinate.y(), 2))==0)) || 
            ((floor(fmod(scaled_coordinate.x(), 2)) ==1) && (floor(fmod(scaled_coordinate.y(), 2))==1))) {
            return color0;
        }
        else{
            return color1;
        }
        }

    std::string toString() const override {
        return tfm::format(
            "CheckerboardTexture[\n"
            "  color0 = %s\n"
            "  colot1 = %s\n"
            "]",
            indent(color0), indent(color1));
    }
};

} // namespace lightwave

REGISTER_TEXTURE(CheckerboardTexture, "checkerboard")
