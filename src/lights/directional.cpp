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
        float d =  Infinity;
        
        return DirectLightSample{.wi = wi, 
                                 .weight = Color(intensity), 
                                 .distance = d};
    }

    EmitLightSample samplePhoton(const Scene &m_scene, Sampler &rng) const override{
        // Sample a point from uniffrom disk
        Point2 unifromDisk = squareToUniformDiskConcentric(rng.next2D());
        Vector normal = direction.normalized();
        // Vectors to store the orthonormal basis
        Vector v1, v2;
        // Build the orthonormal basis
        buildOrthonormalBasis(normal, v1, v2);
        normal = normal.normalized();
        v1 = v1.normalized();
        v2 = v2.normalized();
        
        // We have point in the unitdisk we need to scale such that entire scene can be intersected
        // We get bounds of scene
        Bounds scene_bound = m_scene.getBoundingBox();
        Point scene_center = scene_bound.center();
        float scene_radius = scene_bound.diagonal().length()/2;
        
        // Get point in the disk having span of scene and is centered in the scene
        Point origin = scene_center + scene_radius * (unifromDisk.x() * v1 + unifromDisk.y() * v2);
        // We want light to originate away from scene in direction of light. So we offset the disk in the direction of light by scene radius
        Point offsetOrigin = origin + scene_radius*direction.normalized();
        // Finally we have emitted ray sampled for directional light
        Ray ray = Ray(offsetOrigin, -normal);
        float pdf = InvPi / sqr(scene_radius);
        Color weight = Color(intensity/pdf);

        return EmitLightSample{.ray = ray,
                               .weight = weight};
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
