#include "fresnel.hpp"
#include <lightwave.hpp>

namespace lightwave {

class Dielectric : public Bsdf {
    ref<Texture> m_ior;
    ref<Texture> m_reflectance;
    ref<Texture> m_transmittance;

public:
    Dielectric(const Properties &properties) {
        m_ior           = properties.get<Texture>("ior");
        m_reflectance   = properties.get<Texture>("reflectance");
        m_transmittance = properties.get<Texture>("transmittance");
    }

    BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                      const Vector &wi) const override {
        // the probability of a light sample picking exactly the direction `wi'
        // that results from reflecting or refracting `wo' is zero, hence we can
        // just ignore that case and always return black
        return BsdfEval::invalid();
    }

    BsdfSample sample(const Point2 &uv, const Vector &wo,
                      Sampler &rng) const override {

        float cosTheta = Frame::cosTheta(wo);
        float eta = m_ior->scalar(uv);
        Vector normal = Vector(0,0,1);
        // In case the ray is coming from inside of the dielectrics we need to invert eta cosine of angle and normal vector
        if (cosTheta<0){
            eta = 1/eta;
            cosTheta = -cosTheta;
            // normal = Vector(0,0,-1);
        }

        // Get the Reflectance and transmisttance factor using Fresnel
        float R = fresnelDielectric(cosTheta, eta);
        // Randomly sample value between [0,1] to choose importance for reflectance or transmittance
        float importance_sample = rng.next();
        Vector wi;
        Color weight;
        // If importance sampling is less than reflectance factor we reflect else transmit
        if(importance_sample < R){
            wi = reflect(wo, normal);
            weight  = m_reflectance->evaluate(uv);
        }
        else{
            wi = refract(wo, normal, eta);
            // In case of total internal reflection return invalid bsdf 
            if (wi.isZero()) { 
                return BsdfSample::invalid();
            }
            weight = m_transmittance ->evaluate(uv) / sqr(eta);
        }


        return BsdfSample{
            .wi = wi.normalized(),
            .weight = weight
        };
    }

    BsdfType materialType() const override{
        return BsdfType::Specular;
    }

    std::string toString() const override {
        return tfm::format(
            "Dielectric[\n"
            "  ior           = %s,\n"
            "  reflectance   = %s,\n"
            "  transmittance = %s\n"
            "]",
            indent(m_ior),
            indent(m_reflectance),
            indent(m_transmittance));
    }
};

} // namespace lightwave

REGISTER_BSDF(Dielectric, "dielectric")
