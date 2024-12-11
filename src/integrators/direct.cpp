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
        // We want <Lo(x,wo)> = Le(x,wo) + [fr(wi,x,wo)/(p(wi))] * |cos(theta_i)| <Li(x,wi)> 

        // Intersect ray from camera with scene
        Intersection its = m_scene->intersect(ray, rng);
        Color finalColor = Color(0);
        if (its){
            // This is Le(x, wo). Gives the contribution if intersecting point x has any emission 
            finalColor += its.evaluateEmission().value;
            // Sample the light from the light source
            LightSample light_sample = m_scene->sampleLight(rng);
            // probability of light sampling
            float lightProb = light_sample.probability;

            // We add contribution of light only if there is light source with probabiltiy 
            if (lightProb > 0){
                // Get sample of directlight from the point of intersection to the light source
                DirectLightSample directSample = light_sample.light->sampleDirect(its.position, rng);

                // Test for occlusion
                // Trace along the path of light from point of intersection to light source. Call it secondary ray.
                Ray secRay = Ray(its.position, directSample.wi);
                // Check if the secondary ray hits any object before it reaches light source.
                Intersection secits = m_scene->intersect(secRay, rng);
                // In case it does not hits any object then at point of intersection light reach hence we add contribution.
                if (!(secits && secits.t < directSample.distance)){
                    // The intesection can be behind the light source as well so we need to take light distance into consideration as well
                    // In case there is no occlusion we compute contribution due to the light source in direction wi
                    BsdfEval bsdfValue = its.evaluateBsdf(directSample.wi);
                    // For Monte Carlo Integration we have I = 1/N sum(f/p)
                    // The average and sum takes place in intergator.cpp. we are returning f/p. So we need to divide by probability of light source.
                    finalColor += directSample.weight * bsdfValue.value / lightProb;
                    // This term bsdfValuev= cos(theta) * fr(wi,x,wo) 
                    // Direct sample weight = Li(x, wi)/p(wi) = Le(x, -wi)/p(wi) in case of direct light
                    //So we are adding   [fr(wi,x,wo)/(p(wi))] * |cos(theta_i)| <Li(x,wi)> 
                }
            }
            
            // We need to sample BSDF at given intersection and trace the ray along it
            BsdfSample bsdfSample = its.sampleBsdf(rng);
            // Check if sampled bsdf is valid
            if (!bsdfSample.isInvalid()){
                Ray sampledRay = Ray(its.position, bsdfSample.wi);
                // Intersect any object along the sampled ray
                Intersection sampledits = m_scene->intersect(sampledRay, rng);
                // Evaluate the emission of intersected image and add contribution
                // In case of no intersection evaluate background emission
                // evaluateEmission checks whether instance is there or not and directs to respective case
                // The emission value needs to be weighted by the sample weight
                finalColor += sampledits.evaluateEmission().value * bsdfSample.weight;
            }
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
