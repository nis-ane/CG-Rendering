#include <lightwave/camera.hpp>
#include <lightwave/integrator.hpp>
#include <lightwave/parallel.hpp>

#include <algorithm>
#include <chrono>

#include <lightwave/iterators.hpp>
#include <lightwave/streaming.hpp>
#include <lightwave/photonmap.hpp>
#include <lightwave.hpp>


#include <fstream>



namespace lightwave {

void savePhotonsToCSV(const std::vector<Point>& positions, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for writing: " << filename << std::endl;
        return;
    }

    for (const auto& pos : positions) {
        file << pos.x() << "," << pos.y() << "," << pos.z() << "\n";
    }

    file.close();
    std::cout << "Photon data saved to " << filename << std::endl;
}

std::vector<Point> extractPhotonPositions(const PhotonMap& photonMap) {
    std::vector<Point> positions;
    for (int i = 0; i < photonMap.getNPhotons(); ++i) {
        const Photon& photon = photonMap.getIthPhoton(i);
        positions.push_back(photon.position); // Assuming Photon has a `position` field of type `Vector3`
    }
    return positions;
}

void CustomIntegrator::execute() {
    if (!m_image) {
        lightwave_throw(
            "<integrator /> needs an <image /> child to render into!");
    }
    std::cout<<"This is the starting point"<<std::endl;

    const Vector2i resolution = m_scene->camera()->resolution();
    const Medium *cameraMedia = m_scene->camera()->medium();
    m_image->initialize(resolution);
    //********************//
    // Photon Pass
    // Initialise photon maps
    // Causatics Map, Global map, Volume map
    // Sample rays from light source
    // Store the photon hits 
    //********************//

    //******************** *//
    PhotonMap causticsMap; // Store caustics photons
    int nPhotons = 100000;
    auto sampler = m_sampler->clone();
    // BsdfType prevHit = BsdfType::Light;
    for(int i=0; i<nPhotons; i++){
        LightSample light_sample = m_scene->sampleLight(*sampler);
        // probability of light sampling
        float lightProb = light_sample.probability;
        // We add contribution of light only if there is light source with probabiltiy 
        if (lightProb > 0){
            EmitLightSample photonSample = light_sample.light->samplePhoton(*m_scene, *sampler);
            // for (int j=0; j<nBounce; j++){
            Ray photonRay = photonSample.ray;
            BsdfType prevHit = BsdfType::Light;
            float ior =1;
            for(int j =0; j<3; j++){
                Intersection photonHit = m_scene->intersect(photonRay,  *sampler);
                if(photonHit){
                    // This is specifically done for water surface.
                    if(photonHit.getBsdfType() == BsdfType::Specular){
                        ior =1.33;
                    }
                    else{
                        ior =1;
                    }
                    
                    Color photonPower = photonSample.weight/(nPhotons *sqr(ior));
                    Photon photon = Photon(photonHit.position, photonPower, -photonRay.direction);
                    if(prevHit == BsdfType::Specular && photonHit.getBsdfType() == BsdfType::Diffuse){
                        causticsMap.addPhoton(photon);
                        break;
                    }
                    prevHit = photonHit.getBsdfType();  
                }  
                BsdfSample indirectSample = photonHit.sampleBsdf(*sampler);
                if (!indirectSample.isInvalid()) {
                    // Compute Recursion for indirect light computation
                    photonRay = Ray(photonHit.position, indirectSample.wi);
                }
                else{
                    break;
                }
                
            }
        }
    }
    causticsMap.build();

    //***************** *//
    //Test
    // PhotonMap causticMap;
    // std::vector<Point> points = {
    //     Point(-14, 6, 1),
    //     Point(-12, 2, 1),
    //     Point(-11, -7, 1),
    //     Point(-10, 3, 1),
    //     Point(-8, 5, 1),
    //     Point(-6, -6, 1),
    //     Point(-2, 4, 1),
    //     Point(0, -2, 1),
    //     Point(1, 8, 1),
    //     Point(2, 2, 1),
    //     Point(5, 7, 1),
    //     Point(6, -5, 1),
    //     Point(10, 3, 1),
    //     Point(12, 5, 1),
    //     Point(15, -4, 1)
    // };
    // for(int i=0; i<int(points.size()); i++){
    //     Photon photon = Photon(points[i], Color(0), Vector(1,1,1));
    //     causticMap.addPhoton(photon);
    // } 

    // std::cout<<"Number of caustic is"<<causticMap.getNPhotons()<<std::endl;
    // causticMap.check();
    // causticMap.build();
    std::cout<<"Number of caustic is"<<causticsMap.getNPhotons()<<std::endl;
    // causticMap.check();
    // NearestPhotons np(Point(-8,2,1), 4);
    // np.root_dist = (float*) alloca(sizeof(float)*(causticMap.getNPhotons()+1));
    // float max_dist = 10;
    // np.root_dist[0] = sqr(max_dist);
    // np.index = (const Photon**)alloca(sizeof(Photon*)*(causticMap.getNPhotons()+1));
    // causticMap.locate_photons(&np,1);
    // for(int i=1; i<=4; i++){
    //     std::cout<<np.index[i]->position<<std::endl;
    // }
    // std::cout<<sqrt(np.root_dist[0])<<std::endl;

    
    

    //********************//

    // Render Pass
    // Same as below but need to collect the photon contribution and add them!!
    const float norm = 1.0f / m_sampler->samplesPerPixel();
    Streaming stream{ *m_image };
    ProgressReporter progress{ resolution.product() };
    for_each_parallel(BlockSpiral(resolution, Vector2i(64)), [&](auto block) {
        auto sampler = m_sampler->clone();
        for (auto pixel : block) {
            Color sum;
            for (int sample = 0; sample < m_sampler->samplesPerPixel();
                 sample++) {
                sampler->seed(pixel, sample);
                auto cameraSample = m_scene->camera()->sample(pixel, *sampler);
                if(cameraMedia){
                    cameraSample.ray.medium = cameraMedia;
                    cameraSample.ray.inMedium = true;
                }
                sum += cameraSample.weight * Li(cameraSample.ray, causticsMap, *sampler);
            }
            m_image->get(pixel) = norm * sum;
        }

        progress += block.diagonal().product();
        stream.updateBlock(block);
    });
    progress.finish();

    m_image->save();
    //********************//
}

} // namespace lightwave




/*
// 1. Initialize photon maps
PhotonMap causticsMap; // Store caustics photons
PhotonMap globalMap;   // Store global illumination photons
PhotonMap volumeMap;   // Store photons in participating media

// 2. Emit photons from light sources
const int totalPhotons = 100000; // Total number of photons to trace
for (int i = 0; i < totalPhotons; ++i) {
    Ray photonRay = m_scene->samplePhotonRay(*m_sampler); // Sample photon ray
    float photonPower = 1.0f / totalPhotons;              // Normalize power

    for (int bounce = 0; bounce < maxPhotonBounces; ++bounce) {
        // Intersect photon ray with the scene
        SurfaceInteraction hit;
        if (!m_scene->intersect(photonRay, hit)) break;

        // Check if this hit contributes to caustics
        if (hit.isSpecular() && hit.isCausticsRegion()) {
            causticsMap.store(photonRay.origin, photonRay.direction, photonPower);
        }

        // Update photon ray for next bounce
        BSDF bsdf = hit.bsdf();
        Vector3f newDirection = bsdf.sampleDirection(photonRay.direction, *m_sampler);
        photonRay = Ray(hit.point, newDirection);
    }
}

*/

/*
// Render pass: Add caustics contributions
for_each_parallel(BlockSpiral(resolution, Vector2i(64)), [&](auto block) {
    auto sampler = m_sampler->clone();
    for (auto pixel : block) {
        Color sum;
        for (int sample = 0; sample < m_sampler->samplesPerPixel(); sample++) {
            sampler->seed(pixel, sample);

            // Sample a ray from the camera
            auto cameraSample = m_scene->camera()->sample(pixel, *sampler);
            Color radiance = cameraSample.weight * Li(cameraSample.ray, *sampler);

            // Add caustics contribution
            SurfaceInteraction hit;
            if (m_scene->intersect(cameraSample.ray, hit)) {
                const auto& nearbyPhotons = causticsMap.query(hit.point, radius);
                Color causticsContribution = computePhotonContribution(nearbyPhotons, hit);
                radiance += causticsContribution;
            }

            sum += radiance;
        }
        m_image->get(pixel) = norm * sum;
    }
    progress += block.diagonal().product();
    stream.updateBlock(block);
});
*/


/*
std::vector<Photon> PhotonMap::query(const Vector3f& position, float radius) const {
    // Use KD-tree or hash grid to find photons within the radius
}
*/

/*
Color computePhotonContribution(const std::vector<Photon>& photons, const SurfaceInteraction& hit) {
    Color contribution = Color(0.0f);
    for (const auto& photon : photons) {
        float weight = kernelFunction((hit.point - photon.position).length());
        contribution += photon.power * weight;
    }
    return contribution;
}
*/