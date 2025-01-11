#include <lightwave.hpp>

#include "../core/plyparser.hpp"
#include "accel.hpp"

namespace lightwave {

/**
 * @brief A shape consisting of many (potentially millions) of triangles, which
 * share an index and vertex buffer. Since individual triangles are rarely
 * needed (and would pose an excessive amount of overhead), collections of
 * triangles are combined in a single shape.
 */
class TriangleMesh : public AccelerationStructure {
    /**
     * @brief The index buffer of the triangles.
     * The n-th element corresponds to the n-th triangle, and each component of
     * the element corresponds to one vertex index (into @c m_vertices ) of the
     * triangle. This list will always contain as many elements as there are
     * triangles.
     */
    std::vector<Vector3i> m_triangles;
    /**
     * @brief The vertex buffer of the triangles, indexed by m_triangles.
     * Note that multiple triangles can share vertices, hence there can also be
     * fewer than @code 3 * numTriangles @endcode vertices.
     */
    std::vector<Vertex> m_vertices;
    /// @brief The file this mesh was loaded from, for logging and debugging
    /// purposes.
    std::filesystem::path m_originalPath;
    /// @brief Whether to interpolate the normals from m_vertices, or report the
    /// geometric normal instead.
    bool m_smoothNormals;

protected:
    int numberOfPrimitives() const override { return int(m_triangles.size()); }

    bool intersect(int primitiveIndex, const Ray &ray, Intersection &its,
                   Sampler &rng) const override {

        // hints:
        // * use m_triangles[primitiveIndex] to get the vertex indices of the
        // triangle that should be intersected
        // * if m_smoothNormals is true, interpolate the vertex normals from
        // m_vertices
        //   * make sure that your shading frame stays orthonormal!
        // * if m_smoothNormals is false, use the geometrical normal (can be
        // computed from the vertex positions)

        float det_epsilon = 1e-6f;

        Point O = ray.origin;
        Vector D = ray.direction;
        Vector3i indices = m_triangles[primitiveIndex];
        Vertex v0 = m_vertices[indices.x()];
        Vertex v1 = m_vertices[indices.y()];
        Vertex v2 = m_vertices[indices.z()];
        
        Vector E1 = v1.position-v0.position;
        Vector E2 = v2.position-v0.position;
        Vector N = E1.cross(E2);
        Vector T = O - v0.position;

        Vector P = D.cross(E2);
        Vector Q = T.cross(E1);

        float detM = P.dot(E1);

        // If determinant is 0 then ray is parallel to the plane. 
        // However we consider small value of determinant as also parallel rays
        if (fabs(detM)< det_epsilon){
            return false;
        } 

        float invDet = 1 / detM;
        
        float u = P.dot(T) * invDet;
        if (u<0 || u>1){
            return false;
        }

        float v = Q.dot(D) * invDet;
        if (v<0 || u+v>1){
            return false;
        } 

        float t = Q.dot(E2) * invDet;
        if (t < Epsilon || t > its.t){
            return false;
        }
        const Point position = ray(t);

        its.t = t;
        its.position = position;
        // The direction that hit intersection object is set in scene.cpp line 115 so no need to set it 
        
        // Interpolate for shading normal and uv mapping
        Vector normal;
        Vector2 bary = Vector2(u,v);
        Vertex hit = Vertex::interpolate(bary, v0, v1, v2);
        // The texture coordinates are interpolated on basis of the vectices uv values.
        its.uv  = hit.uv;
        if (m_smoothNormals) {
            // Use interpolated normals if smooth flag is set
            normal = hit.normal;
        }   
        else {
            normal = N;
        }

        its.geometryNormal = N.normalized();
        its.shadingNormal = normal.normalized();
        // its.tangent = E1.normalized();
        its.tangent = (std::fabs(its.shadingNormal.x()) < 0.99) ? Vector(1, 0, 0) : Vector(0, 1, 0);
        return true;
    }

    Bounds getBoundingBox(int primitiveIndex) const override {
        Vector3i indices = m_triangles[primitiveIndex];
        Point v0 = m_vertices[indices.x()].position;
        Point v1 = m_vertices[indices.y()].position;
        Point v2 = m_vertices[indices.z()].position;


        // Calculate the minimum coordinates for the bounding box
        float minX = std::min({v0.x(), v1.x(), v2.x()});
        float minY = std::min({v0.y(), v1.y(), v2.y()});
        float minZ = std::min({v0.z(), v1.z(), v2.z()});

        // Calculate the maximum coordinates for the bounding box
        float maxX = std::max({v0.x(), v1.x(), v2.x()});
        float maxY = std::max({v0.y(), v1.y(), v2.y()});
        float maxZ = std::max({v0.z(), v1.z(), v2.z()});

        // Create and return the bounding box using the calculated min/max points
        return Bounds(Point(minX, minY, minZ), Point(maxX, maxY, maxZ));
    }

    Point getCentroid(int primitiveIndex) const override {
        Vector3i indices = m_triangles[primitiveIndex];
        Point v0 = m_vertices[indices.x()].position;
        Point v1 = m_vertices[indices.y()].position;
        Point v2 = m_vertices[indices.z()].position;
        
        float centroidX = (v0.x() + v1.x() + v2.x()) / 3.0f;
        float centroidY = (v0.y() + v1.y() + v2.y()) / 3.0f;
        float centroidZ = (v0.z() + v1.z() + v2.z()) / 3.0f;

        return Point(centroidX, centroidY, centroidZ);
    }

public:
    TriangleMesh(const Properties &properties) {
        m_originalPath  = properties.get<std::filesystem::path>("filename");
        m_smoothNormals = properties.get<bool>("smooth", true);
        readPLY(m_originalPath, m_triangles, m_vertices);
        logger(EInfo,
               "loaded ply with %d triangles, %d vertices",
               m_triangles.size(),
               m_vertices.size());
        buildAccelerationStructure();
    }

    bool intersect(const Ray &ray, Intersection &its,
                   Sampler &rng) const override {
        PROFILE("Triangle mesh")
        return AccelerationStructure::intersect(ray, its, rng);
    }

    AreaSample sampleArea(Sampler &rng) const override{
        // only implement this if you need triangle mesh area light sampling for
        // your rendering competition
        NOT_IMPLEMENTED
    }

    std::string toString() const override {
        return tfm::format(
            "Mesh[\n"
            "  vertices = %d,\n"
            "  triangles = %d,\n"
            "  filename = \"%s\"\n"
            "]",
            m_vertices.size(),
            m_triangles.size(),
            m_originalPath.generic_string());
    }
};

} // namespace lightwave

REGISTER_SHAPE(TriangleMesh, "mesh")
