/**
 * @file bsdf.hpp
 * @brief Contains the Photon Map interface and related structures.
 */

#pragma once

#include <lightwave.hpp>
#include <lightwave/color.hpp>
#include <lightwave/core.hpp>
#include <lightwave/math.hpp>
#include <numeric>
#include <queue>

namespace lightwave {

/// @brief Structure used for each photon
struct Photon {
    /// @brief The position where photon strikes
    Point position;
    /// @brief Power of the photon
    Color power;
    /// @brief Compressed incident diorection.
    Vector wi;
    /// @brief flag used in kdtree
    short plane; 

    // Returns the position of photon this is accessed in KD tree which is based upon only position
    float operator[](int i) const {return position[i]; }

    Photon() {}
    Photon(Point position, Color power, Vector wi)
        :position(position), power(power), wi(wi) {}
};


/// @brief Structure used for Nearest photon 
struct NearestPhotons {
    /// @brief The position of photon
    Point position;
    /// @brief max photon to be searched while estimating caustic contribution
    int max;
    /// @brief Number of photons found contributing for caustic
    int found;
    /// @brief If Heap structure has been generated or not
    int got_heap;
    /// @brief Pointer to the distances of nearest photons in descending order
    /// The first elemnt is the distance to the farthest photon
    float *root_dist;
    /// @brief Pointer to the index of the Photons
    const Photon **index;

    NearestPhotons() {}
    NearestPhotons(const Point& pos, int maxPhotons)
        : position(pos), max(maxPhotons), found(0), got_heap(0) {}
};


/// @brief The result of evaluating an Caustics .
struct CausticEval {
    /// @brief The color of the radiance estimated using Phtonmap, not including any cosine term.
    Color value;

    static CausticEval invalid() {
        return {
            .value = Color(0),
        };
    }
    /// @brief Reports whether an object has been hit.
    explicit operator bool() const { return value != Color::black(); }
};

//************//
/// @brief A PhotonMap, Map that stores the photons in the kd tress so they can be queried while casutic estimation
class PhotonMap {
    private:
        /// @brief Vector of Photons to be stored in Map
        std::vector<Photon> photons;
        /// @brief Bounding box that encloses all photons. Used to detemine split axis in Kd tree.
        Bounds bbox;
        
        /// @brief Swap function that interchanges the photons. Used to reorder the photons in kd tree
        /// @param ph Pointer to photons
        /// @param a first index to be swapped
        /// @param b second index to be swapped
        void swap(Photon **ph,int a,int b){
            Photon *ph2=ph[a-1];
            ph[a-1]=ph[b-1];
            ph[b-1]=ph2;
        } 

        /// @brief Given median and axis it split the photons into two separate pieces around median.
        /// @param p Pointer to photons
        /// @param start The starting index of the photons to be reorganised
        /// @param end The end index of photons to be reorganised
        /// @param median The median that splits photons into equal halves
        /// @param axis The axis along whihc it is splitted
        void median_split(Photon **p, const int start, const int end, const int median, const int axis){
            int left = start;
            int right = end;
            // The concept is to swap the photons such that they are arranged about median
            while(right>left){
                const float v = p[right-1]->position[axis];
                int i = left-1;
                int j = right;
                for(;;){
                    while(p[++i-1]->position[axis] <v)
                    ;
                    while((p[--j-1]->position[axis]>v) && (j>left))
                    ;
                    if(i>=j)
                        break;
                    swap(p,i,j);
                }
            swap(p, i, right);
            if(i>=median)
                right=i-1;
            if (i<=median)
                left = i+1;
            }
        }

        /// @brief This function balances the segment of the photon list
        /// @param pbal The temporary pointer that will store the balanced photons
        /// @param porg The original photon pointer whihc is not organised
        /// @param index The index of the photon
        /// @param start The starting index of the photons 
        /// @param end The ending index of the photons
        void balance_segment(Photon **pbal, Photon **porg, const int index, const int start, const int end){
            // ******************************//
            // Steps
            // 1. Compute new median
            // 2. Find axis to split 
            // 3. Partition of block arounf median
            // 4. Recursively balance the left and right block

            // 1. Compute new median
            int median = 1;
            while ((4*median)<= (end-start +1))
                median += median;

            if ((3*median)<= (end-start+1)){
                median += median;
                median += start-1;
            }
            else{
                median = end-median+1;
            }

            // 2. Find axis to split
            int axis=2;
            if(bbox.diagonal()[0]>bbox.diagonal()[1] && bbox.diagonal()[0]>bbox.diagonal()[2])
                axis = 0;
            else if(bbox.diagonal()[1]>bbox.diagonal()[2])
                axis = 1;
            
            // 3. Partition of block arounf median
            median_split(porg, start, end, median, axis);

            // Set photon in the balanced list
            pbal[index] = porg[median-1];
            pbal[index]->plane = axis;

            // 4. Balance the left and right blocks Recursively
            // Balance left block
            if(median>start){
                if(start<median-1){
                    const float tmp= bbox.max()[axis];
                    bbox.max()[axis] = pbal[index]->position[axis]; 
                    // index is now 2*index for left child. And end becomes the precedding photon of the median
                    balance_segment(pbal, porg, 2*index, start, median-1);
                    bbox.max()[axis] = tmp;
                }
                // This is leaf node. Only one photon left
                else{
                    pbal[2*index] = porg[start-1];
                }
            } 
            // Balance left block
            if(median<end){
                if(median+1<end){
                    const float tmp= bbox.min()[axis];
                    bbox.min()[axis] = pbal[index]->position[axis]; 
                    // index is now 2*index+1 for right child. And start becomes the following photon of the median
                    balance_segment(pbal, porg, 2*index+1, median+1, end);
                    bbox.min()[axis] = tmp;
                }
                // This is leaf node. Only one photon left
                else{
                    pbal[2*index+1] = porg[end-1];
                }
            } 
        }

        /// @brief Given the organised pointers and the list of photons, the photons are reorganised on basis of pointers
        /// @param p Pointer of blanaced photons
        /// @param photons Vector of photons
        void reorganise(Photon **p, std::vector<Photon>& photons){
            int d, j=1, foo=1;
            Photon foo_photon = photons[j];

            for(int i=1; i<=getNPhotons(); i++){
                d =p[j+1] -photons.data();
                p[j+1] = NULL;
                if (d!=foo)
                    photons[j] = photons[d];
                else { 
                    photons[j] = foo_photon;

                    if(i<getNPhotons()){
                        for(; foo<=getNPhotons(); foo++)
                            if(p[foo+1] != NULL)
                                break;
                        foo_photon = photons[foo];
                        j = foo;
                    }
                    continue;
                }   
                j=d;
            }
        }

        void reorganised_balanced(Photon **pbal, Photon **porg, std::vector<Photon>& photons){
            balance_segment(pbal, porg, 1, 1, getNPhotons());
            reorganise(pbal, photons);
        }



    public:
        PhotonMap() {}

        int getNPhotons() const {return photons.size(); }
        const Photon& getIthPhoton(int i) const { return photons[i]; }

        /// @brief Add photon to the List
        /// @param photon 
        void addPhoton(const Photon& photon) { 
            photons.push_back(photon);
            bbox.extend(photon.position);
            }
        
        /// @brief Given list of photons it directly sets the photon list
        /// @param photons 
        void setPhotons(const std::vector<Photon>& photons) {
            this->photons = photons;
        }
        
        /// @brief Builds the photon map and stores it in KD tree
        void build(){
            if(getNPhotons()>1){
                std::vector<Photon*> photon_ptrs(getNPhotons()), photon_balanced(getNPhotons());
                for (int i = 0; i < getNPhotons(); i++) {
                    photon_ptrs[i] = &photons[i];
                }
                reorganised_balanced(photon_balanced.data(), photon_ptrs.data(), photons);
            }
        }

        /// @brief Locates nearest photons given a position as query
        /// @param np The structure that collected nearest photons. Its position is the point that has been queried 
        /// @param index Yhe index to start as. For root node its 1. This function is called recusrively until max photon is obtained or max distance.
        void locate_photons(NearestPhotons *const np, const int index)const{
            // Photon in the node
            const Photon *p = &photons[index-1];
            // Distance of the test position from the plane in the node
            // Test position is saved in the NearestPhotons.position
            float plane_dist;
            float sqr_photon_dist;
            
            // Recursive examination of nodes
            //*****************************//
            if(2*index+1<getNPhotons()){
                plane_dist = np->position[p->plane] - p->position[p->plane];
                // If sign of distance is positive position lie on right half of the plane
                if(plane_dist>0.0){
                    // Check right block
                    locate_photons(np, 2*index+1);
                    // If distance to splitting plane is less than  distance to photon in root node of max heap
                    if(plane_dist*plane_dist < np->root_dist[0]){
                        // Check left block as well
                        locate_photons(np, 2*index);
                    }
                }
                // If sign of distance is negative position lie on left of the plane
                else{
                    // Check the left block
                    locate_photons(np, 2*index);
                    // If distance to splitting plane is less than  distance to photon in root node of max heap
                    if(plane_dist*plane_dist < np->root_dist[0]){
                        // Check right block as well
                        locate_photons(np, 2*index+1);
                    }
                }
            }

            // Updating Max heap
            //*****************************//
            sqr_photon_dist = sqr((np->position - p->position).length());
            if (sqr_photon_dist < np->root_dist[0]){
                // We found the photon
                if(np->found < np->max){
                    // Heap is not full
                    np->found++;
                    np->root_dist[np->found] = sqr_photon_dist;
                    np->index[np->found] = p;
                }
                else{
                    int j, parent;
                    if(np->got_heap == 0){
                        float dst2;
                        const Photon *phot;
                        int half_found = np->found>>1;
                        for(int k=half_found; k>=1; k--){
                            parent = k;
                            phot = np->index[k];
                            dst2 = np->root_dist[k];
                            while(parent<= half_found){
                                j = parent+parent;
                                if(j<np->found && np->root_dist[j]< np->root_dist[j+1])
                                    j++;
                                if (dst2>= np->root_dist[j])
                                    break;
                                np->root_dist[parent] = np->root_dist[j];
                                np->index[parent] = np->index[j];
                                parent = j;
                            }
                            np->root_dist[parent] = dst2;
                            np->index[parent] = phot;
                        }
                        np->got_heap = 1;
                    }

                    parent =1;
                    j =2;
                    while(j<= np->found){
                        if(j<np->found && np->root_dist[j]<np->root_dist[j+1])
                            j++;
                        if(sqr_photon_dist> np->root_dist[j])
                            break;
                        np->root_dist[parent] = np->root_dist[j];
                        np->index[parent] = np->index[j];
                        parent = j;
                        j+= j;
                    }
                    np->index[parent] = p;
                    np->root_dist[parent] = sqr_photon_dist;
                    np->root_dist[0] = np->root_dist[1];
                }
            }
        }

        void check(){
            for(int i=1; i<=getNPhotons(); i++){
                const Photon *test = &photons[i-1];
                std::cout<<test->position<<test->plane<<std::endl;
            }
        }
};

/// @brief Estimates the Caustic Contribution
/// @param its The intersction where caustic contribution is to be estimated
/// @param causticMap The Caustic Map generated in Photon pass
/// @param nPhotons Number of max photons to be collected for a point
/// @param max_distance Max distance to be searched for photons
/// @return Radiance at intersection point due to caustic photons
inline Color caustic_estimate(Intersection &its, PhotonMap &causticMap, int nPhotons=50, float max_distance = 5){
    NearestPhotons np(its.position, nPhotons);
    np.index = (const Photon**)alloca(sizeof(Photon*)*(causticMap.getNPhotons()+1));
    np.root_dist = (float*) alloca(sizeof(float)*(causticMap.getNPhotons()+1));
    np.root_dist[0] = sqr(max_distance);
    // Locates the nearest photons
    causticMap.locate_photons(&np,1);

    // Get max distance among the nearest photons
    float r_square = np.root_dist[0];
    Color flux = Color(0);
    // Add contribution of found photons
    for(int i=1; i<=np.found; i++){
        Vector photon_direction = np.index[i]->wi;
        BsdfEval bsdfValue = its.evaluateBsdf(photon_direction);
        Color power = np.index[i]->power;
        flux += power * bsdfValue.value;
    }
    flux = flux * Inv2Pi / r_square;
    return flux; 
}

} // namespace lightwave



