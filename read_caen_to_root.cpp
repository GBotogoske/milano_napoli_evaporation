#include "utils/caen_reader.cpp"
#include "src/my_data.cc"
#include "include/my_data.hh"

#include "TFile.h"
#include "TTree.h"
#include "TSystem.h"
#include "TString.h"

void read_caen_to_root(const char* input = "/mnt/usb/milano/20260513_Napoli_ptp/new_data/run5/0_wave0.dat", const char* folder = "data")
{
    CAENWaveDumpReader reader(input);
    long long nEvents = count_caen_events(input);

    TString inputPath = input;
    TString dirName = gSystem->DirName(inputPath.Data());
    TString runName = gSystem->BaseName(dirName.Data());

    gSystem->mkdir(folder, kTRUE);

    // Salva como data/run1.root
    TString output = Form("%s/%s.root", folder, runName.Data());
    TFile* fout = new TFile(output, "RECREATE");
    TTree* tree = new TTree("t", "CAEN waveform data");

    uint32_t channel;
    std::vector<uint16_t>* adc = nullptr;
    double baseline = 0;
    double noise = 0;
    double t0 = 0;
    double tz = 0;

    double integral=0;
    double integralFast=0;
    double amplitude=0;
    double prompt=0;

    tree->Branch("channel", &channel);    
    tree->Branch("adc", &adc);
    tree->Branch("baseline", &baseline);
    tree->Branch("noise", &noise);
    tree->Branch("t0", &t0);
    tree->Branch("tz", &tz);
    tree->Branch("integral", &integral);
    tree->Branch("integralf", &integralFast);
    tree->Branch("amplitude", &amplitude);
    tree->Branch("prompt", &prompt);

    CAENWaveformEvent ev;

    int eventActual=0;

    while (reader.readNext(ev))
    {
        eventActual++;

        std::cout << "\rReading event "
                << eventActual << " / " << nEvents
                << std::flush;

        channel = ev.channel;
        adc = &ev.adc;
        auto data = new my_data(ev.channel, ev.adc);

        data->calc_baseline(20,15);
        data->calc_noise(750);
        data->calc_tstart(800,1050);
        data->calc_tcrossingzero(1150,2000);
        data->calc_integral(950,1175);
        data->calc_fastintegral(950,1000);
        data->calc_prompt();
        data->calc_amplitude(950,1175);

        baseline=data->baseline;
        noise=data->noise;
        t0=data->tstart;
        tz=data->tcrossingzero;
        integral=data->integral;
        integralFast = data->integralfast;
        amplitude = data->amplitude;
        prompt = data->prompt;

        tree->Fill();

        delete data;
    }

    fout->Write();
    fout->Close();

    std::cout << "\n #Saved ROOT file: " << output << std::endl;
}