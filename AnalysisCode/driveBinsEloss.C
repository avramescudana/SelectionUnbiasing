// driveBinsEloss.C -- particle-removal energy loss (startBasis biasType = 3, see BIAS.md
// and eloss_bias.ipynb): every jet loses random particles, each removed with probability
// g = Q(E, eps + s)/Q(E, eps) until one is kept (Q: logit-normal with scale epsBar, width
// sigma), and is rebuilt from the remaining particles. Reference = original pT in the bin;
// biased = pT after the removal in the bin. All outputs carry "_eloss_<set>" in their names.
//
// Usage (run from the AnalysisCode/ directory):
//   root -l -b -q 'driveBinsEloss.C("/path/to/MCOutput/")'
// or with UNBIAS_INPUT_DIR set. The input needs a pTHat range above the bins (jets lose
// pT into them), e.g. MCOutput_4M_hipt (UNBIAS_PTHAT_MIN=60 UNBIAS_PTHAT_MAX=600).
//
// Named parameter sets (UNBIAS_ELOSS_PARAMS, default eb10_s1): epsBar [GeV], sigma.
// UNBIAS_FILL=1: no removal, for comparison (the same jets kept whole, with their original
// pT, see startBasis fillMode); give it its own UNBIAS_TAG, e.g. 4M_hipt_noremoval.
#include "startBasis.C"

void driveBinsEloss(const char* inputDirArg = "") {
  const char* envDir = gSystem->Getenv("UNBIAS_INPUT_DIR");
  const char* inputDir = (inputDirArg && inputDirArg[0]) ? inputDirArg
                         : (envDir && envDir[0])         ? envDir
                         : "";
  if (!inputDir[0]) {
    std::cerr << "driveBinsEloss: no input directory. Pass it as an argument or set UNBIAS_INPUT_DIR." << std::endl;
    return;
  }
  const double p = 8.0, d = 0.1;       // power-law parameters, ignored
  const unsigned rngSeed = 12345;      // same seed for every bin: the same particles are removed
  const double binCenter = -1.0;       // midpoint of the pT window
  const char* subjetTermsFile = "subjet_basis.csv";   // subjet (R, n) terms, see BASIS.md
  const char* eecTermsFile = "eec_basis.csv";         // EEC (A, B, m, E) terms, see BASIS.md
  const int biasType = 3;              // particle removal
  const char* envFill = gSystem->Getenv("UNBIAS_FILL");
  const int fillMode = (envFill && envFill[0]) ? std::atoi(envFill) : 0;   // 1 = no removal

  struct EParams { const char* name; double epsBar, sigma; };
  const EParams sets[] = {
    {"eb10_s1",   10.0, 1.0},
    {"eb20_s0p5", 20.0, 0.5},
  };
  const char* envSet = gSystem->Getenv("UNBIAS_ELOSS_PARAMS");
  const TString setName = (envSet && envSet[0]) ? envSet : "eb10_s1";
  const EParams* es = nullptr;
  for (const EParams& s : sets)
    if (setName == s.name) es = &s;
  if (!es) {
    std::cerr << "driveBinsEloss: UNBIAS_ELOSS_PARAMS=" << setName << " is not a known set (eb10_s1, eb20_s0p5)" << std::endl;
    return;
  }

  const TString filesDir = "../Output/files";
  const TString plotsDir = "../Output/plots";
  gSystem->mkdir(filesDir, kTRUE);
  gSystem->mkdir(plotsDir, kTRUE);

  const char* envTag = gSystem->Getenv("UNBIAS_TAG");
  if (!(envTag && envTag[0])) {
    std::cerr << "driveBinsEloss: UNBIAS_TAG is not set. Name the input sample, e.g. export UNBIAS_TAG=4M_hipt" << std::endl;
    return;
  }
  const TString tag = TString("_eloss_") + setName + "_" + envTag;

  const double bins[][2] = {{100, 140}, {140, 180}};
  for (const auto& b : bins) {
    const TString bin = Form("%g_%g", b[0], b[1]);
    const TString out = filesDir + "/startBasis_" + bin + tag + ".root";
    startBasis(inputDir, out, b[0], b[1], p, d, rngSeed, binCenter,
               filesDir + "/unbiasing_config_" + bin + tag + ".env",
               subjetTermsFile, eecTermsFile, unbiasRootPlotDir(plotsDir),
               biasType, 0.0, es->sigma, 1.0, fillMode, 62.5, es->epsBar);
    unbiasMplStartBasisPlot(out, plotsDir);
  }
}
