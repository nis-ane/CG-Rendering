#include <lightwave.hpp>

namespace lightwave {

/**
 * @brief Visualizes the normal of a shapes by encoding them as color. 
 *
 * @example This integrator can be used as following:
 * @code
 *   <integrator type="normal">
 *     <boolean name="remap" value="false"/>
 *   </integrator>
 * @endcode
 * or equivalently, but more succintly:
 * @code
 *   <integrator type="normal" remap="false"/>
 * @endcode
 */
class NormalIntegrator : public SamplingIntegrator {
    /// @brief Whether to remap the normal vector or not
    bool remap;


public:
    NormalIntegrator(const Properties &properties)
        : SamplingIntegrator(properties) {
        // to parse properties from the scene description, use
        // properties.get(name, default_value) you can also omit the default
        // value if you want to require the user to specify a value
        remap = properties.get<bool>("remap", true);
    }

    /**
     * @brief The job of an integrator is to return a color for a ray produced
     * by the camera model. This will be run for each pixel of the image,
     * potentially with multiple samples for each pixel.
     */

    Color Li(const Ray &ray, Sampler &rng) override {
        Intersection its = m_scene->intersect(ray, rng);
        Vector normal;
        if (its){
            normal= its.shadingNormal;
            if(remap){
                normal = (normal + Vector(1)) /2;
            }
            return Color(normal);
        }

        else{
            return Color(0);
        }   
    }

    /// @brief An optional textual representation of this class, which can be
    /// useful for debugging.
    std::string toString() const override {
        return tfm::format("NormalIntegrator[\n"
                           "  sampler = %s,\n"
                           "  image = %s,\n"
                           "]",
                           indent(m_sampler), indent(m_image));
    }
};

} // namespace lightwave

// this informs lightwave to use our class CameraIntegrator whenever a
// <integrator type="camera" /> is found in a scene file
REGISTER_INTEGRATOR(NormalIntegrator, "normal")
