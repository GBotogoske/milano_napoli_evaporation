#include "TFile.h"
#include "TTree.h"
#include "TSystem.h"
#include "TString.h"
#include "TMath.h"
#include "TH1F.h"
#include "TCanvas.h"
#include "TF1.h"
#include "TStyle.h"

#include <iostream>
#include <string>
#include <algorithm>

Double_t single_alpha(Double_t *x, Double_t *par) // mu, A, sigma, tau
{
    Double_t mu    = par[0];
    Double_t A     = par[1];
    Double_t sigma = par[2];
    Double_t tau   = par[3];

    if (sigma <= 0 || tau <= 0) return 0.0;

    Double_t xx = x[0];

    Double_t expo = (xx - mu)/tau + sigma*sigma/(2.0*tau*tau);

    if (expo > 700.0) return 0.0;

    Double_t f1 = TMath::Exp(expo);

    Double_t arg = (1.0/TMath::Sqrt(2.0)) *
                   ((xx - mu)/sigma + sigma/tau);

    Double_t f2 = TMath::Erfc(arg);

    return (A * tau / 2.0) * f1 * f2;
}

Double_t alpha_spectrum(Double_t *x, Double_t *par)
{
    Double_t par1[4];
    //Double_t par2[4];

    par1[0]=par[0];
    par1[1]=par[1];
    par1[2]=par[2];
    par1[3]=par[3];

  /*   par2[0]=par[0];
    par2[1]=par[4];
    par2[2]=par[5];
    par2[3]=par[6]; */

    return single_alpha(x, par1);//+single_alpha(x, par2);
}

void fit_alpha(std::string filename)
{
    gStyle->SetOptStat(1110);
    gStyle->SetOptFit(1111);

    TFile *f = TFile::Open(filename.c_str(), "READ");

    if (!f || f->IsZombie())
    {
        std::cout << "Erro ao abrir arquivo: " << filename << std::endl;
        return;
    }

    TTree *t = (TTree*)f->Get("t");

    if (!t)
    {
        std::cout << "Erro: TTree 't' nao encontrada." << std::endl;
        f->Close();
        return;
    }

    double integral;
    double prompt;
    double noise;

    t->SetBranchAddress("integral", &integral);
    t->SetBranchAddress("prompt", &prompt);
    t->SetBranchAddress("noise", &noise);

    Int_t entries = (Int_t)t->GetEntries();
    std::cout << "Entries = " << entries << std::endl;

    TH1F *hQ = new TH1F("histCharge", "Charge;Charge;Events", 200, 0, 1.2e6);

    // Importante: o histograma nao fica preso ao arquivo ROOT
    hQ->SetDirectory(0);

    for (int i = 0; i < entries; i++)
    {
        t->GetEntry(i);

        if (prompt > 0.25 && noise < 7.0)
            hQ->Fill(integral);
    }

    f->Close();

    TCanvas *c = new TCanvas("c", "Alpha fit", 1200, 900);

    hQ->SetLineColor(kBlack);
    hQ->SetLineWidth(2);
    hQ->Draw();

    Double_t peak = 870e3;

    Double_t A1 = 0.005;
    Double_t sigma1 = 36e3;
    Double_t tau1 = 113e3;

    /* Double_t A2 = 0.001;
    Double_t sigma2 = 50e3;
    Double_t tau2 = 200e3; */

    Double_t fitMin = 700e3;
    Double_t fitMax = 1200e3;
    TF1 *falpha = new TF1("falpha", alpha_spectrum, fitMin, fitMax, 4);

    falpha->SetParNames("mu", "A1", "sigma1", "tau1");//),"A2", "sigma2", "tau2");
    falpha->SetParameters(peak,A1, sigma1, tau1);//, A2, sigma2, tau2);

    //falpha->SetParLimits(0, 0.0, 1e12);
    //falpha->SetParLimits(1, fitMin, fitMax);
    //falpha->SetParLimits(2, 1.0, 5e5);
    //falpha->SetParLimits(3, 1.0, 5e5);

    falpha->SetLineColor(kRed);
    falpha->SetLineWidth(3);

    hQ->Fit(falpha, "R");

    hQ->Draw();
    falpha->Draw("same");

    c->Modified();
    c->Update();
}