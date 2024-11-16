#include <lightwave.hpp>

namespace lightwave {

class Diffuse : public Bsdf {
    ref<Texture> m_albedo;

public:
    Diffuse(const Properties &properties) {
        m_albedo = properties.get<Texture>("albedo");
    }

    BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                      const Vector &wi) const override {

        //Checking facing normal
        //In case angle between normal and viewing direction is greater than 90 degree we can specify 0 color
        if (wo.z()<0 || wi.z()<0){
            return BsdfEval{.value = Color(0)};
        }
        
        // Surface normal is [0, 0, 1] in local coordinates hence cos theta is its normalized z coordinate 
        // wi should be normalised
        float cosTheta = wi.z();  
        // The bsdfValue is cos(theta) * B(wi, wo)
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = m_albedo->evaluate(uv) * (cosTheta/ M_PI);
        return BsdfEval{.value = bsdfValue};
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {
        NOT_IMPLEMENTED
    }

    std::string toString() const override {
        return tfm::format(
            "Diffuse[\n"
            "  albedo = %s\n"
            "]",
            indent(m_albedo));
    }
};

} // namespace lightwave

REGISTER_BSDF(Diffuse, "diffuse")
