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
        const float cosTheta_i = Frame::absCosTheta(wi); 
        const float cosTheta_o = Frame::absCosTheta(wo);

        // combine evrything in the formula 
        const Color bsdfValue = (reflectance * D * G1_i * G1_o)/(4 * cosTheta_i * cosTheta_o);
        return BsdfEval{.value = bsdfValue};
        // hints:
        // * the microfacet normal can be computed from `wi' and `wo'
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {
        const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));

        // how uch light is reflected
        const Color reflectance = m_reflectance ->evaluate(uv);

        // microfacet normal wm based on outgoing direction wo
        // rng.next2D gives random numbers for sampling
        const Vector wm = microfacet::sampleGGXVNDF(alpha, wo, rng.next2D());

        // compute incoming direction by reflecting the outgoing direction around sampled wm
        const Vector wi = reflect(wo, wm);

        // to make sure that wi is in same hemisphere as the surface normal
        if (!Frame::sameHemisphere(wo, wi)){
            return {}; // invalid sample
        }
        // masking function - for shadowing/masking
        const float G1_o = microfacet::smithG1(alpha, wm, wo);
        const float jacobian = microfacet::detReflection(wm, wo);
        const Color weight = (reflectance * G1_o)/abs(wm.dot(wo));

        // including pdf as part of weight 
        weight / microfacet::pdfGGXVNDF(alpha, wm, wo) * abs(Frame::absCosTheta(wi));
        
        // return bsdf sample
        return BsdfSample{
            .wi = wi,
            .weight = weight,
        };
        // hints:
        // * do not forget to cancel out as many terms from your equations as
        // possible!
        //   (the resulting sample weight is only a product of two factors)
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
