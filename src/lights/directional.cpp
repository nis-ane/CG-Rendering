#include <lightwave.hpp>

namespace lightwave {

class DirectionalLight final : public Light {
    Vector direction;
    Vector intensity;

public:
    DirectionalLight(const Properties &properties) : Light(properties) {
        direction = properties.get<Vector>("direction");
        intensity = properties.get<Vector>("intensity");
    }

    DirectLightSample sampleDirect(const Point &origin,
                                   Sampler &rng) const override {
        
        // The direction of ray id the direction of directional light as all rays arrive parallel
        Vector wi =  direction.normalized();
        // The light source is assumed to be at infinity thus the rays arrive parallel
        float d =  std::numeric_limits<float>::infinity();
        
        return DirectLightSample{.wi = wi, 
                                 .weight = Color(intensity), 
                                 .distance = d};
    }

    bool canBeIntersected() const override { return false; }

    std::string toString() const override {
        return tfm::format(
            "PointLight[\n"
            "]");
    }
};

} // namespace lightwave

REGISTER_LIGHT(DirectionalLight, "directional")
