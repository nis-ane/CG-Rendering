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
                        
        // Need to check if wo and wi are in the same hemisphere
        // Get cosine of angle of wi with the normal
        float cosTheta = Frame::absCosTheta(wi);
        // The bsdfValue is cos(theta) * B(wi, wo)
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = m_albedo->evaluate(uv) * (cosTheta/Pi);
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
