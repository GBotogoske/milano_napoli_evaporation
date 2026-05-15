#ifndef MY_DATA_HH
#define MY_DATA_HH

#include <vector>
#include "TObject.h"

class my_data
{
    public:
        Int_t Channel;
        std::vector<uint16_t> adcs; 
        float integral = 0;
        float amplitude = 0;
        float baseline = 0;
        float noise = 0;
        float tstart = 0;
        float tcrossingzero = 0;
        float integralfast = 0;
        float prompt=0;

        void set_parameters(Int_t ch, const std::vector<uint16_t>& signal);
        my_data();
        my_data(Int_t ch, std::vector<uint16_t> signal);

        void calc_baseline(const double sigma_cut, const double skip_window);
        void calc_noise(const int index);
        void calc_tstart(const int index,const int index_lim);
        void calc_tcrossingzero(const int index,const int index_lim);
        void calc_integral(int start,int end);
        void calc_amplitude(int start,int end);
        void calc_fastintegral(int start,int end);
        void calc_prompt();

};


#endif
