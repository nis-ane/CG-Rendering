#include <lightwave.hpp>

namespace lightwave {

class PointLight final : public Light {
    Point position;
    Vector power;
    Vector intensity;

public:
    PointLight(const Properties &properties) : Light(properties) {
        position = properties.get<Vector>("position");
        power = properties.get<Vector>("power");
        intensity = power * Inv4Pi;

    }

    DirectLightSample sampleDirect(const Point &origin,
                                   Sampler &rng) const override {
        
        // The vector from origin(point where light had intersected) to light position is the direction of the ray
        // The direction is not from light to surface but instead towards the light direction
        Vector rayDirection = position - origin;
        // The distance is length between light poistion and intersection point
        float d = rayDirection.length();
        // We normalise the ray direction to get incident ray direction.
        Vector wi = rayDirection.normalized();

        // We know intensity for point source is the power/ (4* pi* d^2)
        // d is the distance between light source and the surface
        Vector scaled_intensity = intensity/(d*d);
        
        return DirectLightSample{.wi = wi, 
                                 .weight = Color(scaled_intensity),
                                 .distance = d};
    }


    EmitLightSample samplePhoton(const Scene &m_scene, Sampler &rng) const override{
        NOT_IMPLEMENTED
    }

    bool canBeIntersected() const override { return false; }

    std::string toString() const override {
        return tfm::format(
            "PointLight[\n"
            "]");
    }
};

} // namespace lightwave

REGISTER_LIGHT(PointLight, "point")
