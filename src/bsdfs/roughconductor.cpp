#include "fresnel.hpp"
#include "microfacet.hpp"
#include <lightwave.hpp>

namespace lightwave {

class RoughConductor : public Bsdf {
    ref<Texture> m_reflectance;
    ref<Texture> m_roughness;

public:
    RoughConductor(const Properties &properties) {
        m_reflectance = properties.get<Texture>("reflectance");
        m_roughness   = properties.get<Texture>("roughness");
    }

    BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                      const Vector &wi) const override {
        // hints:
        // * the microfacet normal can be computed from `wi' and `wo'

        if (!Frame::sameHemisphere(wo, wi)){
            return BsdfEval::invalid(); // invalid sample
        }

        // Using the squared roughness parameter results in a more gradual
        // transition from specular to rough. For numerical stability, we avoid
        // extremely specular distributions (alpha values below 10^-3)
        const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));

        // reflectance of the texture
        const Color reflectance = m_reflectance->evaluate(uv);

        // computing microfacet normal (half vector)
        const Vector wm = (wi + wo).normalized();

        //microfacet distribution
        const float D = microfacet::evaluateGGX(alpha, wm);

        // computing masking(G1(wi)) and shadowing(G1(wo)) functions
        const float G1_i = microfacet::smithG1(alpha, wm, wi);
        const float G1_o = microfacet::smithG1(alpha, wm, wo);

        // computing cosines for denominator and gives non-negative result
        const float cosTheta_o = Frame::absCosTheta(wo);

        // combine evrything in the formula 
        // bsdf value = fr(wi, x wo) * |cos(theta_i)|
        // So the theta from denominator is cancelled
        const Color bsdfValue = (reflectance * D * G1_i * G1_o)/(4 * cosTheta_o);
        return BsdfEval{.value = bsdfValue};
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {
        // hints:
        // * do not forget to cancel out as many terms from your equations as
        // possible!
        //   (the resulting sample weight is only a product of two factors)

        if(wo.z()<0){
            return BsdfSample::invalid();
        }
        
        const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));

        // how much light is reflected
        const Color reflectance = m_reflectance ->evaluate(uv);

        // microfacet normal wm based on outgoing direction wo
        // rng.next2D gives random numbers for sampling
        const Vector wm = microfacet::sampleGGXVNDF(alpha, wo, rng.next2D());

        // compute incoming direction by reflecting the outgoing direction around sampled wm
        const Vector wi = reflect(wo, wm);
        const float G1_i = microfacet::smithG1(alpha, wm, wi);

        // The weight = fr(wi, x wo) * |cos(theta_i)|/p(wi)
        // fr = [R* D* G(wi) *G(wo)] / [4 *cos(theta_i) * cos(theta_o)]
        // p(wi) = p(wm)/4|wm. wo| = [D*G(wo)|wm.wo|] / [cos(theta_o) * 4|wm.wo|] = [D*G(wo)] / [cos(theta_o) * 4]
        // weight = R * G(wi)
        Color weight = reflectance * G1_i;
        
        // return bsdf sample
        return BsdfSample{
            .wi = wi,
            .weight = weight,
        };
        
    }

    BsdfType materialType() const override{
        return BsdfType::Specular;
    }

    std::string toString() const override {
        return tfm::format(
            "RoughConductor[\n"
            "  reflectance = %s,\n"
            "  roughness = %s\n"
            "]",
            indent(m_reflectance),
            indent(m_roughness));
    }
};

} // namespace lightwave

REGISTER_BSDF(RoughConductor, "roughconductor")
