
#include <lightwave.hpp>
namespace lightwave
{
class Color_Grading : public Postprocess
{
protected:
    /// @brief The input image that is to be processed.
    ref<Image> m_input;
    /// @brief The output image that will be produced.
    ref<Image> m_output;

    void rgbToHsv(const Color &rgb, float &h, float &s, float &v) {
        float r = rgb.r(), g = rgb.g(), b = rgb.b();
        float maxC = std::max({r, g, b});
        float minC = std::min({r, g, b});
        float delta = maxC - minC;

        // Compute hue
        if (delta == 0)
            h = 0;
        else if (maxC == r)
            h = fmod(((g - b) / delta), 6.0f);
        else if (maxC == g)
            h = ((b - r) / delta) + 2.0f;
        else
            h = ((r - g) / delta) + 4.0f;

        h *= 60.0f; // Convert to degrees
        if (h < 0) h += 360.0f; 

        // Compute saturation
        s = (maxC == 0) ? 0 : (delta / maxC);

        // Compute value (brightness)
        v = maxC;
    }

    Color hsvToRgb(float h, float s, float v) { 
        float c = v * s;
        float x = c * (1 - std::fabs(fmod(h / 60.0, 2) - 1));
        float m = v - c;

        float r, g, b;
        if (h < 60) r = c, g = x, b = 0;
        else if (h < 120) r = x, g = c, b = 0;
        else if (h < 180) r = 0, g = c, b = x;
        else if (h < 240) r = 0, g = x, b = c;
        else if (h < 300) r = x, g = 0, b = c;
        else r = c, g = 0, b = x;

        return Color(r + m, g + m, b + m); 
        }

    template <typename T>
    void visualise_vector(std::vector<std::vector<T>> &v){
        for(int i=0;i<v.size();i++){
            for(int j=0;j<v[i].size();j++)
                std::cout<<v[i][j]<<" ";
            std::cout<<std::endl;
        }
    }

    template <typename T>
    std::vector<std::vector<T>> pad_image(std::vector<std::vector<T>> &m_image, int pad=1){
        int r = m_image.size();
        int c = m_image[0].size();
        std::vector<T> row(c+2*pad, 0);
        std::vector<std::vector<T>> pad_image(r+2*pad, row);
        for(int i =0; i<r; i++){
            for(int j=0; j<c; j++){
                pad_image[i+pad][j+pad] = m_image[i][j];
            }
        }
        return pad_image;
    }
    

    template <typename T>
    std::vector<std::vector<T>> convolve_image(std::vector<std::vector<T>> &m_image, std::vector<std::vector<T>> &kernel, int stride=1){
        int r = m_image.size();
        int c = m_image[0].size();
        int kr = kernel.size();
        int kc = kernel[0].size();

        std::vector<T> row(c-kc+1, 0);
        std::vector<std::vector<T>> convolved_image(r-kr+1, row) ;
        
        for(int i=0;i<r-kr+1;i=i+stride){
            for(int j=0;j<c-kc+1;j=j+stride){
                T acc = 0;
                for(int p =0; p<kr; p++){
                    for(int q=0; q<kc; q++){
                        acc += m_image[i+p][j+q] * kernel[p][q];
                    }
                }
                convolved_image[i][j] = acc;
            }
        }
        return convolved_image;
    }

    std::vector<std::vector<float>> Gausssianblur5x5(std::vector<std::vector<float>> &m_image){
        std::vector<std::vector<float>> kernel = {
            {0.000133043, 0.000361689, 0.000917104, 0.00215104, 0.00447329, 0.00801448, 0.0121983, 0.0156962, 0.0121983, 0.00801448, 0.00447329, 0.00215104, 0.000917104, 0.000361689, 0.000133043},
            {0.000361689, 0.000990559, 0.00245714, 0.00583174, 0.0121137, 0.0216718, 0.0317473, 0.0378764, 0.0317473, 0.0216718, 0.0121137, 0.00583174, 0.00245714, 0.000990559, 0.000361689},
            {0.000917104, 0.00245714, 0.00583174, 0.0134544, 0.0278767, 0.0455698, 0.0606233, 0.063183, 0.0606233, 0.0455698, 0.0278767, 0.0134544, 0.00583174, 0.00245714, 0.000917104},
            {0.00215104, 0.00583174, 0.0134544, 0.0313326, 0.0621196, 0.0912724, 0.107479, 0.0912724, 0.0621196, 0.0313326, 0.0134544, 0.00583174, 0.00215104, 0.000917104, 0.000361689},
            {0.00447329, 0.0121137, 0.0278767, 0.0621196, 0.110379, 0.158232, 0.179659, 0.158232, 0.110379, 0.0621196, 0.0278767, 0.0121137, 0.00447329, 0.000917104, 0.000361689},
            {0.00801448, 0.0216718, 0.0455698, 0.0912724, 0.158232, 0.210964, 0.219749, 0.210964, 0.158232, 0.0912724, 0.0455698, 0.0216718, 0.00801448, 0.000917104, 0.000361689},
            {0.0121983, 0.0317473, 0.0606233, 0.107479, 0.179659, 0.219749, 0.219749, 0.219749, 0.179659, 0.107479, 0.0606233, 0.0317473, 0.0121983, 0.000917104, 0.000361689},
            {0.0156962, 0.0378764, 0.063183, 0.0912724, 0.158232, 0.210964, 0.219749, 0.219749, 0.210964, 0.158232, 0.0912724, 0.063183, 0.0378764, 0.000361689, 0.000133043},
            {0.0121983, 0.0317473, 0.0606233, 0.107479, 0.179659, 0.219749, 0.219749, 0.219749, 0.179659, 0.107479, 0.0606233, 0.0317473, 0.0121983, 0.000917104, 0.000361689},
            {0.00801448, 0.0216718, 0.0455698, 0.0912724, 0.158232, 0.210964, 0.219749, 0.210964, 0.158232, 0.0912724, 0.0455698, 0.0216718, 0.00801448, 0.000917104, 0.000361689},
            {0.00447329, 0.0121137, 0.0278767, 0.0621196, 0.110379, 0.158232, 0.179659, 0.158232, 0.110379, 0.0621196, 0.0278767, 0.0121137, 0.00447329, 0.000917104, 0.000361689},
            {0.00215104, 0.00583174, 0.0134544, 0.0313326, 0.0621196, 0.0912724, 0.107479, 0.0912724, 0.0621196, 0.0313326, 0.0134544, 0.00583174, 0.00215104, 0.000917104, 0.000361689},
            {0.000917104, 0.00245714, 0.00583174, 0.0134544, 0.0278767, 0.0455698, 0.0606233, 0.063183, 0.0606233, 0.0455698, 0.0278767, 0.0134544, 0.00583174, 0.00245714, 0.000917104},
            {0.000361689, 0.000990559, 0.00245714, 0.00583174, 0.0121137, 0.0216718, 0.0317473, 0.0378764, 0.0317473, 0.0216718, 0.0121137, 0.00583174, 0.00245714, 0.000990559, 0.000361689},
            {0.000133043, 0.000361689, 0.000917104, 0.00215104, 0.00447329, 0.00801448, 0.0121983, 0.0156962, 0.0121983, 0.00801448, 0.00447329, 0.00215104, 0.000917104, 0.000361689, 0.000133043}
        };
        std::vector<std::vector<float>> padded_image = pad_image(m_image, 7);
        std::vector<std::vector<float>> blurred_image = convolve_image(padded_image, kernel);
        return blurred_image;
    }

    // Function to normalize the 2D vector by dividing each element by the max value in the vector
    void normalizeBlurredMask(std::vector<std::vector<float>>& blurred_mask) {
        // Step 1: Find the maximum value in the 2D vector
        float max_val = 0.0f;
        for (const auto& row : blurred_mask) {
            max_val = std::max(max_val, *std::max_element(row.begin(), row.end()));
        }

        // Step 2: Normalize the 2D vector by dividing each element by max_val
        if (max_val > 0.0f) { // Prevent division by zero
            for (auto& row : blurred_mask) {
                for (auto& elem : row) {
                    elem /= max_val;
                }
            }
        }
    }
 



public:
    Color_Grading(const Properties &properties) : Postprocess(properties)
    {  
        m_input = properties.get<Image>("input");
        m_output = properties.getChild<Image>();
    }


    virtual void execute() override
    {
        const Point2i resolution = m_input->resolution();
        const int width = resolution.x();
        const int height = resolution.y();

        m_output->initialize(resolution);
        
        if (!m_input || !m_output)
            throw std::runtime_error("Input or output image not set for color grading");

        std::vector<float> row(width, 0);
        std::vector<std::vector<float>> mask(height, row);

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                // Get the pixel color
                Color rgb = m_input->get(Point2i(x, y));
                // Enhance blue channel
                float new_b = rgb.b() *1.4;
                Color blue_enhanced_rgb = Color(rgb.r(), rgb.g(), new_b);
                
                // Convert RGB to HSV
                float h, s, v;
                rgbToHsv(blue_enhanced_rgb, h, s, v);

                
                // // If hue is in the blue range (180°–260°)
                if (h >= 95.0f && h <= 250.0f)
                {
                    mask[y][x] = 1.0f;
                }
                m_input->get(Point2i(x, y)) = blue_enhanced_rgb;
            }
        }
        std::vector<std::vector<float>> blurred_mask = Gausssianblur5x5(mask);
        normalizeBlurredMask(blurred_mask);
        std::cout<<height<<width<<std::endl;
        std::cout<<blurred_mask.size()<<blurred_mask[0].size()<<std::endl;

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                // Get the pixel color
                Color rgb = m_input->get(Point2i(x, y));
                
                // Convert RGB to HSV
                float h, s, v;
                rgbToHsv(rgb, h, s, v);

                v = v * (1 - 0.35 * blurred_mask[y][x]);

                // Convert back to RGB
                Color new_rgb = hsvToRgb(h, s, v);

                // Set the modified pixel
                m_output->get(Point2i(x, y)) = new_rgb;
            }
        }
        m_output->save();
        // Show the image on Tev
        Streaming stream{*m_output};
        stream.update();
    }


    std::string toString() const override
    {
        return tfm::format("denoiser");
    }
};

}
REGISTER_POSTPROCESS(Color_Grading, "color_grading")
