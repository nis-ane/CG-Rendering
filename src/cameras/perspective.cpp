#include <lightwave.hpp>

namespace lightwave {

/**
 * @brief A perspective camera with a given field of view angle and transform.
 *
 * In local coordinates (before applying m_transform), the camera looks in
 * positive z direction [0,0,1]. Pixels on the left side of the image ( @code
 * normalized.x < 0 @endcode ) are directed in negative x direction ( @code
 * ray.direction.x < 0 ), and pixels at the bottom of the image ( @code
 * normalized.y < 0 @endcode ) are directed in negative y direction ( @code
 * ray.direction.y < 0 ).
 */
class Perspective : public Camera {
    float aspect_ratio;
    float tanHFov;
    std::string fovAxis;
public:
    Perspective(const Properties &properties) : Camera(properties) {
        // NOT_IMPLEMENTED

        // hints:
        // * precompute any expensive operations here (most importantly
        // trigonometric functions)
        // * use m_resolution to find the aspect ratio of the image
        fovAxis = properties.get<std::string>("fovAxis");
        const float fov = properties.get<float>("fov");
        aspect_ratio = float(m_resolution.x())/float(m_resolution.y());    

        // Compute inverse tan of Half FOV. The angle must be converted to radian
        tanHFov = std::tan((fov / 2) * (M_PI / 180.0f)); 
    }

    CameraSample sample(const Point2 &normalized, Sampler &rng) const override {
        // hints:
        // * use m_transform to transform the local camera coordinate system
        // into the world coordinate system
        float wraped_x=0.0f;
        float wraped_y=0.0f;

        // In case the fovAxis is x axis, We map NDC [-1,1] to [-tanHFov, -tanHfov] for x axis and we need to adjust the y axis according to aspect ratio
        if(fovAxis == "x"){
            wraped_x = normalized.x() * tanHFov;
            wraped_y = (normalized.y()/ aspect_ratio)* tanHFov;
        }

        // In case the fovAxis is y axis, We map NDC [-1,1] to [-tanHFov, -tanHfov] for y axis and we need to adjust the x axis according to aspect ratio
        else if(fovAxis == "y"){
            wraped_x = normalized.x() * tanHFov * aspect_ratio;
            wraped_y = normalized.y() * tanHFov;
        }

        //Transformation of direction vector from CCS to WCS
        Vector direction = Vector(wraped_x, wraped_y, 1);
        Vector wcs_direction = m_transform->apply(direction);

        // Transformation of Origin from CCS to WCS. Origin is (0,0,0) in camera coordinate system.
        Point origin = Point(0.0f,0.0f, 0.0f);
        Point wcs_origin = m_transform->apply(origin);

        // direction vector must be normalized
        return CameraSample{
        .ray = Ray(wcs_origin,
                    wcs_direction.normalized()),
        .weight = Color(1.0f)};
    }

    std::string toString() const override {
        return tfm::format("Perspective[\n"
                           "  width = %d,\n"
                           "  height = %d,\n"
                           "  transform = %s,\n"
                           "]",
                           m_resolution.x(), m_resolution.y(),
                           indent(m_transform));
    }
};

} // namespace lightwave

REGISTER_CAMERA(Perspective, "perspective")
