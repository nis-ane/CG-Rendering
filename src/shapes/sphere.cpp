#include <lightwave.hpp>

namespace lightwave {

/// @brief A sphere in the 3D space, with center at origin [0,0,0] and radius +1.
class Sphere : public Shape { 
    float radius = 1.0f;
    inline void populate(SurfaceEvent &surf, const Point &position) const {
        surf.position = position;

        // Normal points away from the position in opposite direction of origin;
        surf.shadingNormal  = Vector(position.x(), position.y(), position.z()).normalized();
        surf.geometryNormal = Vector(position.x(), position.y(), position.z()).normalized();

        // Tangent and bitangent computation is done in math.hpp
        // So we specify arbitary tangent on basis of normal
        // If normal is aligned with x axis we choose unit vector in y axis else unit vector in x axis.
        surf.tangent = (std::fabs(surf.shadingNormal.x()) < 0.99) ? Vector(1, 0, 0) : Vector(0, 1, 0);

        float phi = atan2(-position.z(), position.x());
        float theta = acos(position.y()/Vector(position).length());

        surf.uv.x() = (Pi + phi)/(2*Pi);
        surf.uv.y() = theta/ Pi;
        // Set to 0 for now
        surf.pdf = 0;
    }
   
public:
    Sphere(const Properties &properties) {}

    bool intersect(const Ray &ray, Intersection &its, Sampler &rng) const override {
        // There can be two intersection of ray with the sphere
        float t0, t1;

        Vector d = ray.direction;
        Point o = ray.origin;

        //Compute the roots of the equation at^2 + bt + c = 0
        float a = 1; //sqr(d.x()) + sqr(d.y()) + sqr(d.z());  //We can omit this a is always 1
        float b = 2*(d.x() * o.x() + d.y() * o.y() + d.z() * o.z());
        float c = sqr(o.x()) + sqr(o.y()) + sqr(o.z()) - sqr(radius);

        float discrim = sqr(b) - 4 * a *c;

        // Discriminant is negative incase the ray doesnt intersect with the sphere 
        if (discrim < 0){
            return false;
        }
        // Discriminant is 0 when there is only single intersecting point. Ray is tangent to the sphere
        else if (discrim == 0){
            t0 = t1 = - 0.5 * b / a;
        }
        // Discriminant is positive when there is double intersection
        else{
            float rootDiscrim = sqrt(discrim);
            float q;
            // Due to floating point precision we compute roots in slight different manner
            // In case b and rootDiscriminant are similar but opposite in sign it will lead to computation error
            // So we compute roots in such a way that they have same sign
            if (b < 0){
                q = - 0.5f *(b - rootDiscrim);
            }
            else {
                q = - 0.5f *(b + rootDiscrim);
            }        
            t0 = q/a;
            t1 = c/q;
        }

        // In case t1 is the nearest we swap the value of t
        if (t1<t0){
            std::swap(t0, t1);
        }   

        //We take nearest point of intersection
        float t = t0;

        // note that we never report an intersection closer than Epsilon (to
        // avoid self-intersections)! we also do not update the intersection if
        // a closer intersection already exists (i.e., its.t is lower than our
        // own t)

        // We first check with above condition with first intersection. 
        // If first intersection doesnt validate then we skip and consider second intersection
        // In case second intersection also fails we have dont update the intersection
        if (t < Epsilon || t > its.t){
            t = t1;
            if (t < Epsilon || t > its.t){
                return false;
            }
        }
            
        // compute the hitpoint
        const Point position = ray(t);

        // we have determined there was an intersection! we are now free to
        // change the intersection object and return true.
        its.t = t;
        populate(its,
                 position); // compute the shading frame, texture coordinates
                            // and area pdf (same as sampleArea)
        return true;
    }

    Bounds getBoundingBox() const override {
        // The sphere has radius 1 hence its diameter spans [-1, +1]
        return Bounds(Point{ -1, -1, -1 }, Point{ +1, +1, +1 }); 
    }

    Point getCentroid() const override {
        // The sphere has the centroid at (0,0,0)
        return Point(0.0f, 0.0f, 0.0f);
    }

    AreaSample sampleArea(Sampler &rng) const override {
        NOT_IMPLEMENTED
    }

    std::string toString() const override { 
        return "Sphere[]";
    } 
};
}
REGISTER_SHAPE(Sphere, "sphere")