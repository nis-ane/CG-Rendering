#include <lightwave.hpp>

namespace lightwave {

float sdSphere(Vector p, float r)
{
    // The sdf is (length of point from origin - radius(r)). 
    // Here sphere is assumed to be at origin centered
    return p.length()-r;
}

float sdBox(Vector p, Vector b )
{
    // The box is assumed to be at center
    // Using symmetry we can only consider the first quadrant 
    // absolute value of p converts it into first quadrant
    // The sdf is (length of point from origin - box dimension(b))
    // In first quadrant there is three region
    // Removing negative values we can generalise distance formula for all three region. (max operation)
    // -> max(abs(p)-b, 0).length
    // The second term is for negative values when point is inside box. The first term is 0 in that case
    // The second term is 0 if point is outside box. It is min distance of point from one of edge. 
    // The values are negative so we we get max q component.

    Vector q = Vector(fabs(p.x()), fabs(p.y()), fabs(p.z())) - b;
    return elementwiseMax(q, Vector(0,0,0)).length() + min(max(q.x(),max(q.y(),q.z())),0.0);
}

float sdRoundBox(Vector p, Vector b, float r )
{
    //For rounding effect we add r. At corner we will have effect of 2 r.
    Vector q = Vector(fabs(p.x())+r, fabs(p.y())+r, fabs(p.z())+r) - b ;
    return elementwiseMax(q, Vector(0,0,0)).length() + min(max(q.x(),max(q.y(),q.z())),0.0); - r;
}

float sdVerticalCapsule(Vector p, float h, float r )
{   
    // Concept is similar to sphere but we decrease the y distance of point from origin 
    // So we get capsule type cylinder
    p.y() -= clamp(p.y(), 0.0, h );
    return p.length()-r;
}

float sdRoundedCylinder(Vector p, float ra, float rb, float h )
{
  Vector2 d = Vector2(Vector2(p.x(),p.z()).length() -2.0*ra+rb, std::fabs(p.y()) - h);
  return min(max(d.x(),d.y()), 0.0) + elementwiseMax(d, Vector2(0,0)).length() - rb;
}

float sdCutHollowSphere(Vector p, float r, float h, float t )
{
    Vector2 q = Vector2(Vector2(p.x(),p.z()).length(), p.y() );
    float w = sqrt(r*r-h*h);
    
    return ((h*q.x()<w*q.y()) ? (q-Vector2(w,h)).length() : 
                                abs(q.length()-r)) - t;
}

float opUnion( float d1, float d2 )
{
    return min(d1,d2);
}
float opSubtraction( float d1, float d2 )
{
    return max(-d1,d2);
}
float opIntersection( float d1, float d2 )
{
    return max(d1,d2);
}
float opXor(float d1, float d2 )
{
    return max(min(d1,d2),-max(d1,d2));
}

float mix(float d2, float d1, float h){
    return d2 * (1.0 - h) + d1 * h;
}

float opSmoothUnion(float d1, float d2, float k )
{
    float h = clamp( 0.5 + 0.5*(d2-d1)/k, 0.0f, 1.0f);
    return mix( d2, d1, h ) - k*h*(1.0-h);
}

float opSmoothSubtraction(float d1, float d2, float k )
{
    float h = clamp( 0.5 - 0.5*(d2+d1)/k, 0.0f, 1.0f);
    return mix( d2, -d1, h ) + k*h*(1.0-h);
}

float opSmoothIntersection(float d1, float d2, float k )
{
    float h = clamp( 0.5 - 0.5*(d2-d1)/k, 0.0f, 1.0f);
    return mix( d2, d1, h ) + k*h*(1.0-h);
}

/// @brief Shape represented by signed distance function
class SDF : public Shape { 
    inline void populate(SurfaceEvent &surf, const Point &position) const {
        surf.position = position;

        surf.shadingNormal  = calcNormal(position);
        surf.geometryNormal = calcNormal(position);

        // Set to 0 for now
        surf.pdf = 0;
    }
   
public:
    SDF(const Properties &properties) {

    }

    float scene(Point p) const {
        Point sphereOrigin_1 = Point(-5,0,0);
        float sphereRadius_1 = 2.0f;
        Point capsuleOrigin = Point(4,0,0);
        Point hollowOrigin = Point(4,2,0);
        float capsuleHeight = 4.0f;
        float capsuleRadius = 1.5f;
        Point boxCenter = Point(-5,0,0);
        Vector boxHalfDim = Vector(1.5f,1.5f,1.5f);

        float f1 = sdSphere(Vector(p - sphereOrigin_1), sphereRadius_1);
        float f2 =  sdVerticalCapsule(Vector(p - capsuleOrigin),capsuleHeight,capsuleRadius/4);
        float f3 = sdBox(Vector(p - boxCenter), boxHalfDim);
        float f4 =  sdCutHollowSphere(Vector(p - hollowOrigin),capsuleRadius, 0.5f, 0.1f);

        float f5 = opSmoothIntersection(f3, f1, 0.0f);
        float f6 = opSmoothUnion(f2, f4, 1.3f);

        return opUnion(f5, f6);
    }

    // The normal at a point is given by the gradient of the isoline
    // We use central difference method to compute the gradient
    Vector calcNormal(Point p) const 
    {
        const float step = 0.0001; 
        return Vector(scene(p+Vector(step, 0, 0)) - scene(p-Vector(step, 0, 0)),
                    scene(p+Vector(0, step, 0)) - scene(p-Vector(0, step, 0)),
                    scene(p+Vector(0, 0, step)) - scene(p-Vector(0, 0, step))).normalized();
    }

    float rayMarch(const Ray &ray) const{
        float min_distance = 0.001;
        int max_steps = 100;
        float totalDist = Epsilon;
        for (int i = 0; i < max_steps; i++) {
            Point p = ray(totalDist);
            float d = scene(p);
            if (d < min_distance){
                break;
            }
            totalDist += d;
            if (totalDist>200){
                break;
            }
        }
        return totalDist;
    }


    bool intersect(const Ray &ray, Intersection &its, Sampler &rng) const override {
        float t = rayMarch(ray);
        if (t>200){
            return false;
        }
    
        Point position = ray(t);

        // we have determined there was an intersection! we are now free to
        // change the intersection object and return true.
        its.t = t;
        populate(its,
                 position); // compute the shading frame, texture coordinates
                            // and area pdf (same as sampleArea)
        return true;
    }

    Bounds getBoundingBox() const override {
        NOT_IMPLEMENTED
        // The sphere has radius 1 hence its diameter spans [-1, +1]
        // return Bounds(Point{ -1, -1, -1 }, Point{ +1, +1, +1 }); 
    }

    Point getCentroid() const override {
        NOT_IMPLEMENTED
        // The sphere has the centroid at (0,0,0)
        // return Point(0.0f, 0.0f, 0.0f);
    }

    AreaSample sampleArea(Sampler &rng) const override {
        NOT_IMPLEMENTED
    }

    std::string toString() const override { 
        return "SDF[]";
    } 
};
}
REGISTER_SHAPE(SDF, "sdf")









