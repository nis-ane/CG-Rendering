#include <lightwave.hpp>

namespace lightwave {

/**
 * @brief A thinlens camera with a given focal length, aperture, field of view angle and transform.
 *
 * In local coordinates (before applying m_transform), the camera looks in
 * positive z direction [0,0,1]. Pixels on the left side of the image ( @code
 * normalized.x < 0 @endcode ) are directed in negative x direction ( @code
 * ray.direction.x < 0 ), and pixels at the bottom of the image ( @code
 * normalized.y < 0 @endcode ) are directed in negative y direction ( @code
 * ray.direction.y < 0 ).
 */
class Thinlens : public Camera {
    float aspect_ratio;
    float tanHFov;
    float aperture_radius;
    float focal_distance;
    float focal_length;
    std::string fovAxis;
public:
    Thinlens(const Properties &properties) : Camera(properties) {
        fovAxis = properties.get<std::string>("fovAxis");
        const float fov = properties.get<float>("fov");
        focal_distance = properties.get<float>("focalDistance");
        const float sensor_size = properties.get<float>("sensorSize", 2);
        const float fstop = properties.get<float>("fstop");

        //Compute aspect ratio
        aspect_ratio = float(m_resolution.x())/float(m_resolution.y());  
          
        // Compute inverse tan of Half FOV. The angle must be converted to radian
        tanHFov = std::tan((fov / 2) * (M_PI / 180.0f)); 
        
        focal_length = sensor_size/(2*tanHFov);
        // Aperture radius is defined in terms of fstop values and focal length
        aperture_radius = (focal_length/fstop)/2;
    }

    CameraSample sample(const Point2 &normalized, Sampler &rng) const override {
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

        // The primary ray has origin at (0,0,0) in CCS and direction towards the pixel value.
        Point origin = Point(0.0f,0.0f, 0.0f);
        Vector direction = Vector(wraped_x, wraped_y, 1);

        // Compute the t parameter for focal plane where the primary and secondary rays intersect 
        // Get the point of convergence
        float ft = focal_distance / direction.z();
        auto ray = Ray(origin, direction.normalized());
        Point convergence = ray(ft);

        // begin by sampling a random position within the lens aperture R
        // Convert [0,1)^2 to [-1,1]^2
        Vector2 offsets = Vector2(rng.next2D());
        Point2 signedOffset = (2 * offsets) - Vector2(1, 1);

        // Convert signed offset into uniform disk concentric offsets
        Vector2 concentric_offset;

        // To avoid divide by 0 we handle case for (0,0) separately
        if (signedOffset.x() == 0 && signedOffset.y() == 0)
            concentric_offset = Vector2(0.0f ,0.0f);
        
        float theta, r;
        if (abs(signedOffset.x()) > abs(signedOffset.y())) {
            r = signedOffset.x();
            theta = (M_PI / 4.0f) * (signedOffset.y() / signedOffset.x());
        } else {
            r = signedOffset.y();
            theta = (M_PI / 2.0f) - (M_PI / 4.0f) * (signedOffset.x() / signedOffset.y());
        }
        concentric_offset =  r * Vector2(std::cos(theta), std::sin(theta));

        // Scale the concentric offset by aperture radius to get offset over the aperture area
        const auto originPlusApertureOffset =
            origin.cast<float>() + Vector(concentric_offset*aperture_radius , 0.0f);

        // Secondary ray has origin at (primary_origin+ offest)
        // and is directed towards the convergence point
        Vector secondary_direction = Vector(convergence - originPlusApertureOffset);

        //Transformation of direction vector from CCS to WCS
        Vector wcs_direction = m_transform->apply(secondary_direction);

        // Transformation of Origin from CCS to WCS. Origin is (0,0,0) in camera coordinate system.
        Point wcs_origin = m_transform->apply(originPlusApertureOffset);

        // direction vector must be normalized
        return CameraSample{
        .ray = Ray(wcs_origin,
                    wcs_direction.normalized()),
        .weight = Color(1.0f)};
    }

    std::string toString() const override {
        return tfm::format("Thinlens[\n"
                           "  width = %d,\n"
                           "  height = %d,\n"
                           "  focal_length = %f, \n"
                           "  transform = %s,\n"
                           "]",
                           m_resolution.x(), m_resolution.y(), focal_length,
                           indent(m_transform));
    }
};

} // namespace lightwave

REGISTER_CAMERA(Thinlens, "thinlens")
