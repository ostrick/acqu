//--Description
// ROOT macro replicating the operations of PlotPi0WithoutScaling.ipynb
//
//  * opens a ROOT file (default: Acqu_4He-pi0-my_88-89.root)
//  * reads the histograms pi0Mass, missingEnergy, openingAngle, missingMass
//  * performs a Gaussian fit to pi0Mass in the range [110, 145] MeV
//  * prints amplitude, mean, sigma, their errors and chi2/ndf
//  * draws a 2x2 summary plot (fit overlay, fit window, parameter box, legend)
//  * writes the result as PNG and PDF
//
// Usage (batch):
//   root -l -b -q 'PlotPi0WithoutScaling.C'
//   root -l -b -q 'PlotPi0WithoutScaling.C("Acqu_4He-pi0-my_88-89.root")'
//   root -l -b -q 'PlotPi0WithoutScaling.C("in.root","out.png","out.pdf")'
//
#include "TBox.h"
#include "TCanvas.h"
#include "TColor.h"
#include "TF1.h"
#include "TFile.h"
#include "TH1.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TLine.h"
#include "TPad.h"
#include "TPaveText.h"
#include "TStyle.h"
#include "TString.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

namespace
{
const int kNumberHistograms = 4;
const char* const kHistogramNames[kNumberHistograms] = {
  "pi0Mass", "missingEnergy", "openingAngle", "missingMass"
};

// Fit range for the pi0 mass in histogram-axis units (MeV).
const double kFitLower = 110.0;
const double kFitUpper = 145.0;
}

//---------------------------------------------------------------------------
void PlotPi0WithoutScaling(
  const char* inputFileName = "Acqu_4He-pi0-my_88-89.root",
  const char* outputPng = "Pi0WithoutScaling_2x2.png",
  const char* outputPdf = "Pi0WithoutScaling_2x2.pdf")
{
  // matplotlib default colours "tab:blue" and "tab:red"
  const Color_t lineColour = static_cast<Color_t>(TColor::GetColor("#1f77b4"));
  const Color_t fitColour = static_cast<Color_t>(TColor::GetColor("#d62728"));

  gStyle->SetOptStat(0);
  gStyle->SetOptFit(0);

  // ---- open input file and clone the histograms --------------------------
  TFile* inputFile = TFile::Open(inputFileName, "READ");
  if(!inputFile || inputFile->IsZombie())
    {
      std::cerr << "Could not open ROOT file: " << inputFileName << std::endl;
      delete inputFile;
      return;
    }

  TH1* histograms[kNumberHistograms] = {nullptr};
  for(int i = 0; i < kNumberHistograms; ++i)
    {
      TH1* source = dynamic_cast<TH1*>(inputFile->Get(kHistogramNames[i]));
      if(!source)
        {
          std::cerr << "Histogram '" << kHistogramNames[i] << "' is missing in "
                    << inputFileName << std::endl;
          inputFile->Close();
          delete inputFile;
          return;
        }
      histograms[i] = dynamic_cast<TH1*>(
        source->Clone((std::string(kHistogramNames[i]) + "_plot").c_str()));
      if(!histograms[i])
        {
          std::cerr << "Could not clone histogram '" << kHistogramNames[i]
                    << "'." << std::endl;
          inputFile->Close();
          delete inputFile;
          return;
        }
      histograms[i]->SetDirectory(nullptr);
    }
  inputFile->Close();
  delete inputFile;

  // ---- Gaussian fit of the pi0 mass --------------------------------------
  TH1* pi0Mass = histograms[0];
  TF1* gaussian = new TF1("pi0_gaussian", "gaus", kFitLower, kFitUpper);

  const int peakBin = pi0Mass->GetMaximumBin();
  const double sigmaGuess = std::max(
    pi0Mass->GetRMS() / 2.0,
    static_cast<double>(pi0Mass->GetBinWidth(peakBin)));
  gaussian->SetParameters(pi0Mass->GetBinContent(peakBin),
                          pi0Mass->GetBinCenter(peakBin),
                          sigmaGuess);

  const Int_t fitStatus = pi0Mass->Fit(gaussian, "QRSN");
  if(fitStatus != 0)
    {
      std::cerr << "Gaussian fit failed (ROOT status " << fitStatus << ")."
                << std::endl;
      return;
    }

  const double amplitude = gaussian->GetParameter(0);
  const double mean = gaussian->GetParameter(1);
  const double sigma = std::abs(gaussian->GetParameter(2));
  const double amplitudeError = gaussian->GetParError(0);
  const double meanError = gaussian->GetParError(1);
  const double sigmaError = gaussian->GetParError(2);
  const double chi2 = gaussian->GetChisquare();
  const int ndf = gaussian->GetNDF();

  std::printf("Read:        %s\n", inputFileName);
  std::printf("Amplitude = %.3f +- %.3f\n", amplitude, amplitudeError);
  std::printf("Mean      = %.3f +- %.3f\n", mean, meanError);
  std::printf("Sigma     = %.3f +- %.3f\n", sigma, sigmaError);
  std::printf("chi2/ndf  = %.2f / %d = %.3f\n",
              chi2, ndf, ndf > 0 ? chi2 / ndf : 0.0);

  // ---- 2x2 summary plot --------------------------------------------------
  // 12 x 9 inch at 180 dpi, as in the notebook
  TCanvas* canvas = new TCanvas("canvas_pi0_without_scaling",
                                "pi0 without scaling", 2160, 1620);
  canvas->Divide(2, 2, 0.001, 0.001);

  for(int i = 0; i < kNumberHistograms; ++i)
    {
      canvas->cd(i + 1);
      gPad->SetGrid(1, 1);
      gPad->SetLeftMargin(0.13);
      gPad->SetRightMargin(0.05);
      gPad->SetBottomMargin(0.13);
      gPad->SetTopMargin(0.13);

      TH1* histogram = histograms[i];
      histogram->SetTitle(kHistogramNames[i]);
      if(std::string(histogram->GetYaxis()->GetTitle()).empty())
        histogram->GetYaxis()->SetTitle("Counts");

      const double minimum = std::min(0.0, histogram->GetMinimum());
      const double maximum = 1.1 * histogram->GetMaximum();
      histogram->SetMinimum(minimum);
      histogram->SetMaximum(maximum);

      histogram->SetLineColor(lineColour);
      histogram->SetLineWidth(2);
      histogram->Draw("HIST");

      // horizontal zero line (matplotlib axhline(0.0))
      TLine* zeroLine = new TLine(histogram->GetXaxis()->GetXmin(), 0.0,
                                  histogram->GetXaxis()->GetXmax(), 0.0);
      zeroLine->SetLineColor(kBlack);
      zeroLine->SetLineWidth(1);
      zeroLine->Draw("same");

      if(i == 0)
        {
          // shaded fit window (drawn behind the histogram line)
          TBox* fitWindow = new TBox(kFitLower, minimum, kFitUpper, maximum);
          fitWindow->SetFillColorAlpha(fitColour, 0.06);
          fitWindow->SetLineWidth(0);
          fitWindow->Draw("same");
          histogram->Draw("HIST SAME");
          zeroLine->Draw("same");

          // Gaussian fit curve
          gaussian->SetLineColor(fitColour);
          gaussian->SetLineWidth(2);
          gaussian->Draw("SAME");

          // parameter box (top right)
          TPaveText* fitInfo = new TPaveText(0.58, 0.70, 0.95, 0.92, "NDC");
          fitInfo->SetFillColor(kWhite);
          fitInfo->SetFillStyle(1001);
          fitInfo->SetBorderSize(1);
          fitInfo->SetLineColor(kGray + 1);
          fitInfo->SetTextAlign(31);
          fitInfo->AddText(Form("#mu = %.2f #pm %.2f", mean, meanError));
          fitInfo->AddText(Form("#sigma = %.2f #pm %.2f", sigma, sigmaError));
          fitInfo->AddText(Form("#chi^{2}/ndf = %.1f/%d", chi2, ndf));
          fitInfo->Draw();

          // legend (top left, to avoid the parameter box)
          TLegend* legend = new TLegend(0.12, 0.75, 0.40, 0.88);
          legend->SetBorderSize(0);
          legend->SetFillStyle(0);
          legend->AddEntry(gaussian, "Gau#ss-Fit", "l");
          legend->Draw();
        }
    }

  // figure title = input file name (matplotlib figure.suptitle)
  const std::string fileName(inputFileName);
  const std::string::size_type slash = fileName.find_last_of("/\\");
  const std::string fileLabel =
    (slash == std::string::npos) ? fileName : fileName.substr(slash + 1);
  canvas->cd();
  TLatex* figureTitle = new TLatex(0.5, 0.985, fileLabel.c_str());
  figureTitle->SetNDC();
  figureTitle->SetTextAlign(22);
  figureTitle->SetTextSize(0.022);
  figureTitle->Draw();

  canvas->Modified();
  canvas->Update();

  // ---- write PNG and PDF -------------------------------------------------
  if(outputPng && outputPng[0] != '\0')
    {
      canvas->Print(outputPng);
      std::cout << "Wrote " << outputPng << std::endl;
    }
  if(outputPdf && outputPdf[0] != '\0')
    {
      canvas->Print(outputPdf);
      std::cout << "Wrote " << outputPdf << std::endl;
    }
}
