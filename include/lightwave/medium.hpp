// /**
//  * @file bsdf.hpp
//  * @brief Contains the Bsdf interface and related structures.
//  */

#pragma once

#include <lightwave/color.hpp>
#include <lightwave/core.hpp>
#include <lightwave/math.hpp>

namespace lightwave {


class PhaseFunction
{
public:
    // evaluate phase function
    virtual float evaluate(const Vector& wo, const Vector& wi) const = 0;

    // sample incident direction
    // its pdf is propotional to the shape of phase function
    // virtual float sampleDirection(const Vector& wo, Sampler& sampler,
    //                             Vector& wi) const = 0;
};

// https://pbr-book.org/3ed-2018/Volume_Scattering/Phase_Functions#PhaseHG
class HenyeyGreenstein : public PhaseFunction
{
private:
    const float g;

public:
    HenyeyGreenstein(float g) : g(g) {}

    float evaluate(const Vector& wo, const Vector& wi) const override
    {
        const float cosTheta = wo.dot(wi);
        const float denom = 1 + g * g + 2 * g * cosTheta;
        return Inv4Pi * (1 - g * g) / (denom * std::sqrt(denom));
    }
};

/// procedural noise).
class Medium : public Object {
protected:
    ref<PhaseFunction> m_phase;
public:
    /**
     * @brief Returns the color at a given texture coordinate.
     * For most applications, the input point will lie in the unit square
     * [0,1)^2, but points outside this domain are also allowed.
     */
    PhaseFunction *phase() const { return m_phase.get();}

    virtual float getStepSize()const {return 0;}
    virtual float get_sigma()const {return 0;}
    virtual float getScatteringfactor() const {return 0;}
    virtual float transmittance(const Vector& p1, const Vector& p2,
                        Sampler& rng) const {
        // arbitrary mapping from RGB images to scalar values (typically those
        // will be grayscale anyway and we would ideally have a separate texture
        // interface for scalar values)
        return 1;
    }
    virtual float attenuation(const float dist)const {return 0;}
};

} // namespace lightwave

