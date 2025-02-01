#include <lightwave.hpp>

#include "fresnel.hpp"
#include "microfacet.hpp"

namespace lightwave {

struct DiffuseLobe {
    Color color;

    BsdfEval evaluate(const Vector &wo, const Vector &wi) const {
        // hints:
        // * copy your diffuse bsdf evaluate here
        // * you do not need to query a texture, the albedo is given by `color`

         // Need to check if wo and wi are in the same hemisphere
        if (!Frame::sameHemisphere(wo, wi)){
            return BsdfEval::invalid();
        }

        // Get cosine of angle of wi with the normal
        float cosTheta = Frame::absCosTheta(wi);
        // The bsdfValue is cos(theta) * B(wi, wo)
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = color * (cosTheta * InvPi);
        return BsdfEval{.value = bsdfValue};
    }

    BsdfSample sample(const Vector &wo, Sampler &rng) const {
        // hints:
        // * copy your diffuse bsdf evaluate here
        // * you do not need to query a texture, the albedo is given by `color`

        if(wo.z()<0){
            return BsdfSample::invalid();
        }
        // Get the sample direction sampled in cosine hemisphere
        Vector samplesDir = squareToCosineHemisphere(rng.next2D());
        // Get its probability density in sampled direction
        float pdf = cosineHemispherePdf(samplesDir);
        // In case pdf is 0 we have invalid Bsdf Sample
        if(pdf == 0){
            return BsdfSample::invalid();
        }
        // Evaluate the weigth
        // Weight = cos(theta) * B(wi, wo)/pdf
        // For Diffuse surface B(wi, wo) = albedo/pi
        Color bsdfValue = color * InvPi;
        float cosTheta = Frame::absCosTheta(samplesDir);
        Color weight = bsdfValue * cosTheta/pdf;

        // return te sample
        return BsdfSample{
            .wi = samplesDir.normalized(),
            .weight = weight
        };
    }
};

struct MetallicLobe {
    float alpha;
    Color color;

    BsdfEval evaluate(const Vector &wo, const Vector &wi) const {
        // hints:
        // * copy your roughconductor bsdf evaluate here
        // * you do not need to query textures
        //   * the reflectance is given by `color'
        //   * the variable `alpha' is already provided for you

         // hints:
        // * the microfacet normal can be computed from `wi' and `wo'
        
        if (!Frame::sameHemisphere(wo, wi)){
            return BsdfEval::invalid(); // invalid sample
        }

        // reflectance of the texture
        const Color reflectance = color;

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

    BsdfSample sample(const Vector &wo, Sampler &rng) const {
        // hints:
        // * copy your roughconductor bsdf sample here
        // * you do not need to query textures
        //   * the reflectance is given by `color'
        //   * the variable `alpha' is already provided for you

        if(wo.z()<0){
            return BsdfSample::invalid();
        }
        // how much light is reflected
        const Color reflectance = color;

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
};

class Principled : public Bsdf {
    ref<Texture> m_baseColor;
    ref<Texture> m_roughness;
    ref<Texture> m_metallic;
    ref<Texture> m_specular;

    mutable bool isDiffuse = false;

    struct Combination {
        float diffuseSelectionProb;
        DiffuseLobe diffuse;
        MetallicLobe metallic;
    };

    Combination combine(const Point2 &uv, const Vector &wo) const {
        const auto baseColor = m_baseColor->evaluate(uv);
        const auto alpha = std::max(float(1e-3), sqr(m_roughness->scalar(uv)));
        const auto specular = m_specular->scalar(uv);
        const auto metallic = m_metallic->scalar(uv);
        const auto F =
            specular * schlick((1 - metallic) * 0.08f, Frame::cosTheta(wo));

        const DiffuseLobe diffuseLobe = {
            .color = (1 - F) * (1 - metallic) * baseColor,
        };
        const MetallicLobe metallicLobe = {
            .alpha = alpha,
            .color = F * Color(1) + (1 - F) * metallic * baseColor,
        };

        const auto diffuseAlbedo = diffuseLobe.color.mean();
        const auto totalAlbedo =
            diffuseLobe.color.mean() + metallicLobe.color.mean();
        return {
            .diffuseSelectionProb =
                totalAlbedo > 0 ? diffuseAlbedo / totalAlbedo : 1.0f,
            .diffuse  = diffuseLobe,
            .metallic = metallicLobe,
        };
    }

public:
    Principled(const Properties &properties) {
        m_baseColor = properties.get<Texture>("baseColor");
        m_roughness = properties.get<Texture>("roughness");
        m_metallic  = properties.get<Texture>("metallic");
        m_specular  = properties.get<Texture>("specular");
    }

    BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                      const Vector &wi) const override {
        PROFILE("Principled")

        const auto combination = combine(uv, wo);

        // hint: evaluate `combination.diffuse` and `combination.metallic` and
        // combine their results
        BsdfEval diffuse_bsdf = combination.diffuse.evaluate(wo, wi);
        BsdfEval mettalic_bsdf = combination.metallic.evaluate(wo, wi);
        return BsdfEval{.value = diffuse_bsdf.value + mettalic_bsdf.value};
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {
        PROFILE("Principled")

        const auto combination = combine(uv, wo);

        // hint: sample either `combination.diffuse` (probability
        // `combination.diffuseSelectionProb`) or `combination.metallic`
        float importance_sample = rng.next();
        
        BsdfSample combination_sample;
        // If importance sampling is less than reflectance factor we reflect else transmit
        if(importance_sample < combination.diffuseSelectionProb){
            isDiffuse = true;
            BsdfSample diffuse_sample = combination.diffuse.sample(wo, rng);
            diffuse_sample.weight /= combination.diffuseSelectionProb;
            // combination_sample = combination.diffuse.sample(wo, rng);
            return diffuse_sample;
        }
        else{
            isDiffuse = false;
            BsdfSample mettalic_sample = combination.metallic.sample(wo, rng);
            mettalic_sample.weight /= (1-combination.diffuseSelectionProb);
            // combination_sample = combination.metallic.sample(wo, rng);
            return mettalic_sample;
        }
        // return combination_sample;
    }

    BsdfType materialType() const override{
        // return BsdfType::Diffuse;
        if(isDiffuse){
            return BsdfType::Diffuse;
        }
        else{
            return BsdfType::Specular;
        }    
    }

    std::string toString() const override {
        return tfm::format("Principled[\n"
                           "  baseColor = %s,\n"
                           "  roughness = %s,\n"
                           "  metallic  = %s,\n"
                           "  specular  = %s,\n"
                           "]",
                           indent(m_baseColor), indent(m_roughness),
                           indent(m_metallic), indent(m_specular));
    }
};

} // namespace lightwave

REGISTER_BSDF(Principled, "principled")
