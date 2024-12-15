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
        if (!Frame::sameHemisphere(wo, wi)){
            return BsdfEval::invalid();
        }

        // Get cosine of angle of wi with the normal
        float cosTheta = Frame::absCosTheta(wi);
        // The bsdfValue is cos(theta) * B(wi, wo)
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = m_albedo->evaluate(uv) * (cosTheta * InvPi);
        return BsdfEval{.value = bsdfValue};
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {
        
        if(wo.z()<=0){
            return BsdfSample::invalid();
        }
        // Get the sample direction sampled in cosine hemisphere
        Vector samplesDir = squareToCosineHemisphere(rng.next2D());

        if (samplesDir.z() <= 0.0f) {
            return BsdfSample::invalid();
        }
        // Get its probability density in sampled direction
        float pdf = cosineHemispherePdf(samplesDir);
        // In case pdf is 0 we have invalid Bsdf Sample
        if(pdf == 0){
            return BsdfSample::invalid();
        }
        // Evaluate the weigth
        // Weight = cos(theta) * B(wi, wo)/pdf
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = m_albedo->evaluate(uv) * InvPi;
        float cosTheta = Frame::absCosTheta(samplesDir);
        Color weight = bsdfValue * cosTheta/(pdf);

        // return te sample
        return BsdfSample{
            .wi = samplesDir.normalized(),
            .weight = weight
        };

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
