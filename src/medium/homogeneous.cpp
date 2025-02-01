#include <lightwave.hpp>
#include <lightwave/medium.hpp>

namespace lightwave {

class HomogeneousMedium : public Medium {
    float sigma_a;
    float sigma_s;
    float sigma_t;
    float g;

public:
    HomogeneousMedium(const Properties &properties) {
        sigma_a = properties.get<float>("absorption");
        sigma_s = properties.get<float>("scattering");
        sigma_t = sigma_a + sigma_s;
        g = properties.get<float>("asymmetry");
        m_phase = ref<PhaseFunction>(new HenyeyGreenstein(g));
    }
    // bool sampleMedium(const Ray& ray, float distToSurface,
    //                 Sampler& rng, Vector& pos, Vector& dir,
    //                 Vector& throughput) const override{
    //     NOT_IMPLEMENTED
    //     }

    float get_sigma() const override {
         return sigma_a; 
         }
    float getScatteringfactor()const override{
        return sigma_s;
    }
    float transmittance(const Vector& p1, const Vector& p2,
                        Sampler& rng)const override {
        NOT_IMPLEMENTED
        }

    float attenuation(const float dist)const override{
        return exp(-dist * (sigma_t));
    }
     
    std::string toString() const override {
        return tfm::format(
            "Diffuse[\n"
            "  absorption = %s\n"
            "  scattering = %s\n"
            "]",
            indent(sigma_a),indent(sigma_s));
    }
};

} // namespace lightwave

REGISTER_MEDIUM(HomogeneousMedium, "homogeneous")
