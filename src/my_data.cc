#include "../include/my_data.hh"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <unordered_map>

void my_data::set_parameters(Int_t ch, const std::vector<uint16_t> &signal)
{
    this->adcs = signal;
    this->Channel = ch;
}

my_data::my_data()
{
}

my_data::my_data(Int_t ch, std::vector<uint16_t> signal)
{
    this->set_parameters(ch,signal);
}

void my_data::calc_baseline(const double sigma_cut, const double skip_window)
{
    if (this->adcs.empty())
    {
        this->baseline = 0;
        return;
    }

    std::unordered_map<int, int> freq;
    for (auto val : this->adcs) 
    {
        freq[val]++;
    }
    auto max_it = std::max_element(freq.begin(), freq.end(),
                                   [](auto& a, auto& b){ return a.second < b.second; });
    double mode = static_cast<double>(max_it->first);

    std::vector<double> valid_points;
    double low = mode - sigma_cut;
    double high = mode + sigma_cut;

    for (size_t i = 0; i < this->adcs.size(); ++i)
    {
        double val = this->adcs[i];
        if (val >= low && val <= high) 
        {
            valid_points.push_back(val);
        } 
        else 
        {
            // se encontrou pico, pula N bins
            i += static_cast<size_t>(skip_window);
        }
    }
    // Média dos pontos válidos
    if (!valid_points.empty())
    {
        this->baseline = std::accumulate(valid_points.begin(), valid_points.end(), 0.0) / valid_points.size();
    } else 
    {
        this->baseline = mode;
    }
}
void my_data::calc_noise(const int index)
{
    this->noise = 0;
    for(int i = 0; i<index; i++)
    {
        double delta = this->adcs[i] - this->baseline;
        this->noise += delta * delta;
    }
    this->noise = std::sqrt(this->noise/index);
}

void my_data::calc_tstart(const int index, const int index_lim)
{
    float threshold = this->baseline + 5 * this->noise;

    for (int i = index + 1; i < index_lim ; ++i) 
    {
        if (this->adcs[i] > threshold && this->adcs[i - 1] <= threshold) 
        {
            
            float x1 = (i - 1);
            float y1 = this->adcs[i - 1];
            float x2 = i;
            float y2 = this->adcs[i];
            float m = (float)((y2 - y1) / (x2 - x1));
            float t0 = x1 + (float)((threshold - y1) / m);
            this->tstart = t0;
            return;
        }
    }

    this->tstart = -1000; //error
    return; 
}

void my_data::calc_tcrossingzero(const int index, const int index_lim)
{
    float threshold = this->baseline + 5 * this->noise;
    if(index>0)
    {
        for (int i = index + 1; i < index_lim ; ++i) 
        {
            if (this->adcs[i] < threshold && this->adcs[i - 1] >= threshold) 
            {
                
                float x1 = (i - 1);
                float y1 = this->adcs[i - 1];
                float x2 = i;
                float y2 = this->adcs[i];
                float m = (float)((y2 - y1) / (x2 - x1));
                float tend = x1 + (float)((threshold - y1) / m);
                this->tcrossingzero = tend;
                return;
            }
        }
    }
    this->tcrossingzero = -1000; //error
    return; 
}

void my_data::calc_integral(int start, int end)
{
    this->integral = 0;
    if(start != -1000 && end != -1000)
    {
        if(end >= start)
        {
            for(int i = start; i<=end ; i++)
            {
                this->integral+=(this->adcs[i]-this->baseline);
            }
            return;

        }
    }
    this->integral=-1000;
    return;
}

void my_data::calc_fastintegral(int start, int end)
{
    this->integralfast = 0;
    if(start != -1000 && end != -1000)
    {
        if(end >= start)
        {
            for(int i = start; i<=end ; i++)
            {
                this->integralfast+=(this->adcs[i]-this->baseline);
            }
            return;

        }
    }
    this->integralfast=-1000;
    return;
}

void my_data::calc_prompt()
{
    if(this->integral != 0)
    {
        this->prompt=this->integralfast/this->integral;
    }
    else
    {
        this->prompt=-1000;
    }

}


void my_data::calc_amplitude(int start, int end)
{
    this->amplitude = -1000;
    if(start != -1000 && end != -1000)
    {
        if(end >= start)
        {
            for(int i = start; i<=end ; i++)
            {
                double value = this->adcs[i]-this->baseline;
                if(this->amplitude < value)
                {
                    this->amplitude = value;
                }
            }
        }
        
    }
    return;
}
