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
                    // Photon power is supposed to computed as
                    // Power = Li * (eta_i/eta_e)^2 / nPhoton
                    // Power = Li / (nPhoton * ior^2) // This is for water surface bounce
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
    // Build caustic Map
    causticsMap.build();
        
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