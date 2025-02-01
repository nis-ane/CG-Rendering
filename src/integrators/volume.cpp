#include <lightwave.hpp>

namespace lightwave {

/**
 * @brief Visualizes the normal of a shapes by encoding them as color. 
 *
 * @example This integrator can be used as following:
 * @code
 *   <integrator type="volume">
 *    
 *   </integrator>
 * @endcode
 * or equivalently, but more succintly:
 * @code
 *
 * @endcode
 */
class VolumeIntegrator : public CustomIntegrator {
    int max_Depth;

public:
    VolumeIntegrator(const Properties &properties)
        : CustomIntegrator(properties) {
        // to parse properties from the scene description, use
        // properties.get(name, default_value) you can also omit the default
        // value if you want to require the user to specify a value
        max_Depth = properties.get<int>("depth", 2);
    }

    /**
     * @brief The job of an integrator is to return a color for a ray produced
     * by the camera model. This will be run for each pixel of the image,
     * potentially with multiple samples for each pixel.
     */

    float phase(const float &g, const float &cos_theta){
        float denom = 1 + g*g - 2*g*cos_theta;
        return Inv4Pi * (1-g*g)/(denom* sqrtf(denom));
    }

    //     Color Li(const Ray &ray, PhotonMap &casuticMap, Sampler &rng) override { 
        
    //     Intersection its = m_scene->intersect(ray, rng);
    //     if (its){
    //         //Camera is outside and it enters medium. So we need to extend the ray
    //         if(ray.inMedium == false && its.isMediumTransition() == true){

    //         }
    //         Color backgroundColor = VRecursionLi(ray, casuticMap, rng, 0);

    //         if(!its.isMediumTransition()){
    //             return backgroundColor;
    //         }
    //         float sigma_a = 0.1;
    //         float sigma_s = 0.1;
    //         float g = 0.8;

    //         Ray mediaRay = Ray(its.position, ray.direction.normalized());
    //         Intersection exitits = m_scene->intersect(mediaRay, rng);
        
    //         float t1 = exitits.t;
    //         // float t1 = its.t;
    //         Point exit_pos = mediaRay(t1);

    //         float distance = t1;
    //         float T = exp(-distance*sigma_a);
    //         // Color backgroundColor = Color(0.572f, 0.772f, 0.921f);
    //         Color volumeColor = Color(0.3565,0.69824,1);
    //         // Color lightColor = Color(1.3, 0.3, 0.9);
    //         // Color background_through = T* backgroundColor + (1-T) * volumeColor;
    //         // return background_through;

    //         // float step_size = 0.5;
    //         // int ns = ceil(t1/step_size);
    //         int ns =20;
    //         float step_size = t1/ns;

    //         float transparency = 1; // initialize transparency to 1
    //         Color result = Color(0); // initialize the volume color to 0

    //         // current sample transparency
    //         float sample_attenuation = exp(-step_size * (sigma_a+sigma_s));
    //         for (int n = 0; n < ns; ++n) {
    //             float t = step_size * (n + 0.5);
    //             // Point sample_pos = mediaRay(t);
    //             Point sample_pos = mediaRay(t);

    //             // attenuate volume object transparency by current sample transmission value
    //             transparency *= sample_attenuation;

    //             LightSample light_sample = m_scene->sampleLight(rng);
    //             // probability of light sampling
    //             float lightProb = light_sample.probability;

    //             // We add contribution of light only if there is light source with probabiltiy 
    //             if (lightProb > 0){
    //                 // Get sample of directlight from the point of intersection to the light source
    //                 DirectLightSample directSample = light_sample.light->sampleDirect(sample_pos, rng);

    //                 // Test for occlusion
    //                 // Trace along the path of light from point of intersection to light source. Call it secondary ray.
    //                 Ray secRay = Ray(sample_pos, directSample.wi);
    //                 // Check if the secondary ray hits any object before it reaches light source.
    //                 Intersection secits = m_scene->intersect(secRay, rng);
    //                 if (secits.isMediumTransition()){
    //                 // In case it hits any object then at point of intersection light does not reach hence we return contribution of background environment map
    //                 // The intesection can be behind the light source as well so we need to take light distance into consideration as well
    //                 // if (!(secits && secits.t < directSample.distance)){  
    //                 //     // In case there is no occlusion we compute contribution due to the light source in direction wi
    //                 //     BsdfEval bsdfValue = its.evaluateBsdf(directSample.wi);
    //                 //     // For Monte Carlo Integration we have I = 1/N sum(f/p)
    //                 //     // The average and sum takes place in intergator.cpp. we are returning f/p. So we need to divide by probability of light source.
    //                 //     // This term bsdfValuev= cos(theta) * fr(wi,x,wo) 
    //                 //     // Direct sample weight = Li(x, wi)/p(wi) = Le(x, -wi)/p(wi) in case of direct light
    //                 //     finalColor += directSample.weight * bsdfValue.value / lightProb;
    //                 //     //So we are adding
    //                 //     //[fr(wi,x,wo)/(p(wi))] * |cos(theta_i)| <Li(x,wi)> 
    //                 // }
    //                 // float cos_theta = mediaRay.direction.dot(directSample.wi);
    //                 Color lightColor = directSample.weight;
    //                 float cos_theta = mediaRay.direction.dot(directSample.wi);
    //                 float light_attenuation = exp(-secits.t * (sigma_a+sigma_s));
    //                 result += transparency * volumeColor * light_attenuation * sigma_s* step_size * phase(g, cos_theta);
    //                 }


    //             // // In-Scattering. Find the distance traveled by light through 
    //             // // the volume to our sample point. Then apply Beer's law.
    //             // if (hit_object->intersect(sample_pos, light_dir, isect_vol) && isect_vol.inside) {
    //             //     float light_attenuation = exp(-isect_vol.t1 * sigma_a);
    //             //     // attenuate in-scattering contrib. by the transmission of all samples accumulated so far
    //             //     result += transparency * light_color * light_attenuation * step_size;
    //             // }
    //             }
    //         }

    //         // combine background color and volumetric object color
    //         return backgroundColor * transparency + result;
    //     }
    //     else{
    //         return its.evaluateEmission().value;
    //     }  
    // }

    Color Li(const Ray &ray, PhotonMap &casuticMap, Sampler &rng) override { 
        return VRecursionLi(ray,casuticMap, rng, 0);
    }
   

private:
     Color VRecursionLi(const Ray &ray, PhotonMap &casuticMap, Sampler &rng, int depth){
        if (depth >= max_Depth) {
            return Color(0);
        }
        // Intersect ray from camera with scene
        Intersection its = m_scene->intersect(ray, rng);
        Color finalColor = Color(0);
        Color backgroundColor = Color(0);
        if (its){
            // This is Le(x, wo). Gives the con tribution if intersecting point x has any emission 
            finalColor += its.evaluateEmission().value;
            if(its.getBsdfType() == BsdfType::Diffuse){
                finalColor += caustic_estimate(its, casuticMap);
            }

            // For last bounce we dont add direct light contribution to avoid double counting 
            if(depth<max_Depth-1){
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
                    // In case it hits any object then at point of intersection light does not reach hence we return contribution of background environment map
                    // The intesection can be behind the light source as well so we need to take light distance into consideration as well
                    if (!(secits && secits.t < directSample.distance)){  
                    // In case there is no occlusion we compute contribution due to the light source in direction wi
                    BsdfEval bsdfValue = its.evaluateBsdf(directSample.wi);
                    // For Monte Carlo Integration we have I = 1/N sum(f/p)
                    // The average and sum takes place in intergator.cpp. we are returning f/p. So we need to divide by probability of light source.
                    // This term bsdfValuev= cos(theta) * fr(wi,x,wo) 
                    // Direct sample weight = Li(x, wi)/p(wi) = Le(x, -wi)/p(wi) in case of direct light
                    finalColor += directSample.weight * bsdfValue.value / lightProb;
                    //So we are adding
                    //[fr(wi,x,wo)/(p(wi))] * |cos(theta_i)| <Li(x,wi)> 
                    }
                }
            }
            // In case of indirect light <Li(x, wi)> is not direct contribution of light sample
            // ⟨𝐿𝑖 (𝑥,𝜔𝑖)⟩ = ⟨𝐿𝑜 (RT(𝑥,𝜔𝑖),−𝜔𝑖)⟩
            // So we need to ray trace along wi to find the intersection point. 
            // Sample BSDF at the intersection to get wi
            BsdfSample indirectSample = its.sampleBsdf(rng);
            if (!indirectSample.isInvalid()) {
                Ray sampledRay;
                bool mediumChange;
                if(its.isMediumTransition()){
                    if (indirectSample.wi.dot(-ray.direction)<0){
                        mediumChange = true;
                    }
                    else{
                        mediumChange = false;
                    }
                }

                if(ray.inMedium ^ mediumChange){
                    // Compute Recursion for indirect light computation
                    sampledRay = Ray(its.position, indirectSample.wi, true);
                    sampledRay.medium = its.getMedium();
                }
                else{
                    sampledRay = Ray(its.position, indirectSample.wi, false);
                }
                Color indirectLight = VRecursionLi(sampledRay, casuticMap, rng, depth + 1);
                //indirectSample weight = cos(theta) * fr(wi,x,wo) / p(wi) 
                //indirectLight = <Li(x, wi)>
                backgroundColor = indirectLight * indirectSample.weight;
                //So we are adding
                //[fr(wi,x,wo)/(p(wi))] * |cos(theta_i)| <Li(x,wi)> 
            }
            if(ray.medium){
                // int ns =20;
                // float step_size = its.t/ns;
                float step_size = 5;
                // int ns = its.t/step_size;
                int ns = ceil(its.t / step_size);
                step_size = its.t/ ns;

                float transparency = 1; // initialize transparency to 1
                Color result = Color(0); // initialize the volume color to 0

                // current sample transparency
                // float sample_attenuation = exp(-step_size * (sigma_a+sigma_s));
                float sample_attenuation = ray.medium->attenuation(step_size);
                for (int n = 0; n < ns; ++n) {
                    float t = step_size * (n + 0.5);
                    // Point sample_pos = mediaRay(t);
                    Point sample_pos = ray(t);

                    // attenuate volume object transparency by current sample transmission value
                    transparency *= sample_attenuation;

                    LightSample light_sample = m_scene->sampleLight(rng);
                    // probability of light sampling
                    float lightProb = light_sample.probability;

                    // We add contribution of light only if there is light source with probabiltiy 
                    if (lightProb > 0){
                        // Get sample of directlight from the point of intersection to the light source
                        DirectLightSample directSample = light_sample.light->sampleDirect(sample_pos, rng);

                        // Test for occlusion
                        // Trace along the path of light from point of intersection to light source. Call it secondary ray.
                        Ray secRay = Ray(sample_pos, directSample.wi);
                        // Check if the secondary ray hits any object before it reaches light source.
                        Intersection secits = m_scene->intersect(secRay, rng);
                        if (secits.isMediumTransition()){
                            Color lightColor = directSample.weight;
                            // float cos_theta = ray.direction.dot(directSample.wi);
                            float light_attenuation = ray.medium->attenuation(secits.t);
                            float phaseFactor = ray.medium->phase()->evaluate(-ray.direction, directSample.wi);
                            float scatteringFactor = ray.medium->getScatteringfactor();
                            result += transparency * lightColor * light_attenuation * step_size * scatteringFactor* phaseFactor;
                        }
                    }
                }
                finalColor += backgroundColor *transparency + result;

            }
            else{
                finalColor += backgroundColor;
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
        return tfm::format("VolumeIntegrator[\n"
                           "  sampler = %s,\n"
                           "  image = %s,\n"
                           "]",
                           indent(m_sampler), indent(m_image));
    }
};

} // namespace lightwave

// this informs lightwave to use our class NormalIntegrator whenever a
// <integrator type="volume" /> is found in a scene file
REGISTER_INTEGRATOR(VolumeIntegrator, "volume")





 