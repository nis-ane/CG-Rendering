#include <lightwave.hpp>

namespace lightwave {

//****************************************//
// Basic Primitives SDF
//****************************************//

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

float sdCappedCone(Vector p, float h, float r1, float r2)
{
    Vector2 q = Vector2(Vector2(p.x(),p.z()).length(), p.y());
    Vector2 k1 = Vector2(r2,h);
    Vector2 k2 = Vector2(r2-r1,2.0*h);
    Vector2 ca = Vector2(q.x()-min(q.x(),(q.y()<0.0)?r1:r2), abs(q.y())-h);
    Vector2 cb = q - k1 + k2*clamp((k1-q).dot(k2)/k2.dot(k2), 0.0, 1.0 );
    float s = (cb.x()<0.0 && ca.y()<0.0) ? -1.0 : 1.0;
    return s*sqrt( min(ca.dot(ca), cb.dot(cb)) );
}

float sdCutSphere(Vector p, float r, float h )
{
  // sampling independent computations (only depend on shape)
  float w = sqrt(r*r-h*h);

  // sampling dependant computations
  Vector2 q = Vector2(Vector2(p.x(),p.z()).length(), p.y());
  float s = max( (h-r)*q.x()*q.x()+w*w*(h+r-2.0*q.y()), h*q.x()-w*q.y());
  return (s<0.0) ? q.length()-r :
         (q.x()<w) ? h - q.y()     :
                   (q-Vector2(w,h)).length();
}

//****************************************//
// Comibination operations
//****************************************//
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

        surf.tangent = (std::fabs(surf.shadingNormal.x()) < 0.99) ? Vector(1, 0, 0) : Vector(0, 1, 0);
        // Set to 0 for now
        surf.pdf = 0;
    }
   
public:
    SDF(const Properties &properties) {

    }

    /// @brief Creates Shape of idol represented by signed distance function
    float scene(Point p) const {
        // Create Vertical Capsule
        Point capsuleOrigin = Point(0,0,0);
        float capsuleHeight = 4.0f;
        float capsuleRadius = 1.5f;

        float fCapsule =  sdVerticalCapsule(Vector(p - capsuleOrigin),capsuleHeight,capsuleRadius);

        // Create Hollow Sphere as base
        Point hollowOrigin = Point(0,1.5f,0);
        float hollowRadius = capsuleRadius*2;
        float hollowHeight = 0.0f;
        float hollowthickness = 0.4f;

        float fHollowsphere =  sdCutHollowSphere(Vector(p - hollowOrigin),hollowRadius, hollowHeight, hollowthickness);

        // Union of Capsule and Hollow Sphere
        float f = opSmoothUnion(fCapsule, fHollowsphere, 0.5f);

        Point coneOrigin = Point(4.5f,1.75f,0);
        float conebottomRadius = 3.0f;
        float conetopRadius = 1.0f;
        float coneHeight = 3.0f;
        float coneHollowThickness = 0.8f;

        // We need to rotate cone 
        Transform coneTransform;
        Vector rotationAxis(0, 0, 1);
        float rotationAngle = -90.0f * (M_PI / 180.0f); // Convert degrees to radians
        coneTransform.rotate(rotationAxis, rotationAngle);
        coneTransform.translate(Vector(coneOrigin));

        // The point needs to be rotated in inverse
        Point pW2Cone = coneTransform.inverse(p); 
        float fCappedConeouter = sdCappedCone(Vector(pW2Cone),coneHeight, conebottomRadius, conetopRadius);
        float fCappedConeinner = sdCappedCone(Vector(pW2Cone),coneHeight, conebottomRadius-coneHollowThickness, conetopRadius-coneHollowThickness);
        
        // Subtract box from cone to get half cone
        Point boxCenter = Point(-1.6f,0,0);
        Vector boxHalfDim = Vector(1.5f,3.0f,3.2f);
        float fbox = sdBox(Vector(pW2Cone-boxCenter), boxHalfDim);
        float fHalfCone = opSmoothSubtraction(fbox, fCappedConeouter, 0.5f);

        // Combine Half cone and previous shape
        f = opSmoothUnion(fHalfCone, f, 0.2f);

        // Subtract inner cone to get groove structure
        f = opSmoothSubtraction(fCappedConeinner, f, 0.3f);

        // Finally combine the base
        Point cutSphereCenter = Point(0,-2.6f,0);
        float fbase = sdCutSphere(Vector(p-cutSphereCenter), 3.0f, 0.0f);

        // Return the signed distance function of whole shape
        return opSmoothUnion(f, fbase, 0.3f);
    }

    // The normal at a point is given by the gradient of the isoline
    // We use central difference method to compute the gradient
    Vector calcNormal(Point p) const 
    {
        const float step = 1e-4; 
        return Vector(scene(p+Vector(step, 0, 0)) - scene(p-Vector(step, 0, 0)),
                    scene(p+Vector(0, step, 0)) - scene(p-Vector(0, step, 0)),
                    scene(p+Vector(0, 0, step)) - scene(p-Vector(0, 0, step))).normalized();
    }

    float rayMarch(const Ray &ray) const{
        // We consider intersection if the minimum distance of sdf with ray is less than 0.001
        float min_distance = 1e-6;
        // We march for certain steps only if we dont find intersection we return false
        int max_steps = 100;

        //If the Object is very very close to camera we should consider next intersection
        // So our starting position would be epsilon away from camera origin
        float totalDist = Epsilon;

        // Iterate until intersection or max steps
        for (int i = 0; i < max_steps; i++) {

            //Get current position on the ray
            Point p = ray(totalDist);

            // Get value of sdf at that position
            // i.e. min value of distance from nearest object
            float d = scene(p);

            // if intersection found exit 
            if (d < min_distance){
                break;
            }

            // if not update the position along the ray
            totalDist += d;

            // if total distance travelled is higher than 200 exit loop
            if (totalDist>200){
                break;
            }
        }
        return totalDist;
    }


    bool intersect(const Ray &ray, Intersection &its, Sampler &rng) const override {
        // Perform Ray marching
        float t = rayMarch(ray);
        // If the diatance of ray travelled is higher than 200 assume the ray doesnt intersect and goes to infinity
        if (t>200){
            return false;
        }
        // If ray intersects get the position 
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
        // The bounds are defined on basis of the shape that has been created
        return Bounds(Point{ -3, -2.6, -3 }, Point{ +4.5, +5.5, +3 }); 
    }

    Point getCentroid() const override {
        return Point(0.0f, 0.0f, 0.0f);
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









