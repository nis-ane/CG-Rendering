#include <lightwave.hpp>

namespace lightwave {

/**
 * @brief Visualizes the normal of a shapes by encoding them as color. 
 *
 * @example This integrator can be used as following:
 * @code
 *   <integrator type="direct">
 *    
 *   </integrator>
 * @endcode
 * or equivalently, but more succintly:
 * @code
 *
 * @endcode
 */
class DirectLightIntegrator : public SamplingIntegrator {
    /// @brief Whether to remap the normal vector or not


public:
    DirectLightIntegrator(const Properties &properties)
        : SamplingIntegrator(properties) {
        // to parse properties from the scene description, use
        // properties.get(name, default_value) you can also omit the default
        // value if you want to require the user to specify a value
    }

    /**
     * @brief The job of an integrator is to return a color for a ray produced
     * by the camera model. This will be run for each pixel of the image,
     * potentially with multiple samples for each pixel.
     */

    Color Li(const Ray &ray, Sampler &rng) override {
        // Intersect ray from camera with scene
        Intersection its = m_scene->intersect(ray, rng);

        if (its){
            // Sample the light from the light source
            LightSample light_sample = m_scene->sampleLight(rng);
            // Get sample of directlight from the point of intersection to the light source
            DirectLightSample directSample = light_sample.light->sampleDirect(its.position, rng);

            // Test for occlusion
            // Trace along the path of light from point of intersection to light source. Call it secondary ray.
            Ray secRay = Ray(its.position, directSample.wi);
            // Check if the secondary ray hits any object before it reaches light source.
            Intersection secits = m_scene->intersect(secRay, rng);
            // In case it hits any object then at point of intersection light does not reach hence we return contribution of background environment map
            if (secits){
                // The intesection can be behind the light source as well so we need to take light distance into consideration as well
                if (secits.t < directSample.distance){
                    return its.evaluateEmission().value;
            }
            }
            // In case there is no occlusion we compute contribution due to the light source in direction wi
            BsdfEval bsdfValue = its.evaluateBsdf(directSample.wi);
            Color finalColor = directSample.weight * bsdfValue.value;
            return finalColor;
        }
        // else return background environment
        else{
            return its.evaluateEmission().value;
        }   
    }

    /// @brief An optional textual representation of this class, which can be
    /// useful for debugging.
    std::string toString() const override {
        return tfm::format("DirectLightIntegrator[\n"
                           "  sampler = %s,\n"
                           "  image = %s,\n"
                           "]",
                           indent(m_sampler), indent(m_image));
    }
};

} // namespace lightwave

// this informs lightwave to use our class NormalIntegrator whenever a
// <integrator type="normal" /> is found in a scene file
REGISTER_INTEGRATOR(DirectLightIntegrator, "direct")
