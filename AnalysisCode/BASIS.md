# Basis functions in the unbiasing fit

## Fit

`unbias_weights.cc` gives every biased jet $i$ the weight

$$w_i = w_i^{\mathrm{gen}}\,\exp\!\Big(-\sum_k \lambda_k\, g_k(\mathrm{jet}_i) - \lambda_N\Big),$$

with the $\lambda_k$ fitted (Adam) so that the reweighted means $\langle g_k\rangle$ match those of the reference (`tRef`), and $\lambda_N$ the analytic normalisation.

- Targets: $c_k = \sum_{\mathrm{ref}} w\,g_k / \sum_{\mathrm{ref}} w$ ([unbias_weights.cc:819](unbias_weights.cc#L819)).
- Each $g_k$ is divided by $|c_k|$ during the fit (`--scale-basis target`, [unbias_weights.cc:891](unbias_weights.cc#L891)).
- Loss: $\sum_k \big[(c_k - d_k)/(c_k + d_k)\big]^2$, $d_k$ the reweighted mean; $\sum_k \lambda_k g_k$ is clamped to $\pm 10$ ([unbias_weights.cc:1001](unbias_weights.cc#L1001)).
- The per-jet $g_k$ and labels are stored in the output (`tweights.g_basis`, `tbasis_target.g_basis`, `meta.basis_labels`).

## Inputs

- Jets: anti-$k_{\mathrm{T}}$, $R = 0.4$, E-scheme, $p_{\mathrm{T}} > 20$ GeV ([PYTHIA/ppjets_root.cc:161](../PYTHIA/ppjets_root.cc#L161)), $|\eta| < 2.4$ ([startBasis.C:539](startBasis.C#L539)).
- Constituents: all final-state visible particles, no $p_{\mathrm{T}}$ or $\eta$ cut ([PYTHIA/ppjets_root.cc:168](../PYTHIA/ppjets_root.cc#L168)), massless ($p_{\mathrm{T}}, \eta, \phi$ only).
- `biasType = 3`: the biased jets have only their remaining constituents.
- Normalisation: `norm` = `Unbiasing.BinCenter`, the bin midpoint ([startBasis.C:277](startBasis.C#L277)): 120 GeV (100–140), 160 GeV (140–180). Overrides: `--eec-norm`, `--subjet-norm`.

## Energy correlators (EEC)

$$g = \sum_{i<k,\ \Delta R_{ik} < E} \Delta R_{ik}^{-A}\,\big[\ln \Delta R_{ik}\big]^{B}\, z_{ik}^{\,m},\qquad z_{ik} = \frac{p_{\mathrm{T},i}\,p_{\mathrm{T},k}}{\mathrm{norm}^2}$$

`EECBasisFunction` ([basis_functions.h:293](basis_functions.h#L293)), pairs from `build_constituent_pairs` ([basis_functions.h:243](basis_functions.h#L243)).

- Distinct pairs $i < k$, both $p_{\mathrm{T}} > 0$; $\Delta R$ in $(\eta, \phi)$.
- $\Delta R > 0.001 \times 100/\mathrm{norm}$ (`--dR-min`).
- $\Delta R < E \times 100/\mathrm{norm}$, $E$ from the CSV ([unbias_weights.cc:606](unbias_weights.cc#L606)).
- $[\ln \Delta R]^B$ only for $B > 0$; $\ln \Delta R < 0$, so the term has sign $(-1)^B$.
- $A < 0$ gives $\Delta R^{|A|}$; $m$ is an integer ($2m$ powers of constituent $p_{\mathrm{T}}$).

[eec_basis.csv](eec_basis.csv) (`A,B,m,E`), 15 terms:

| $A$ | $B$ | $m$ | $E$ | $E$ used, 100–140 | $E$ used, 140–180 |
|---|---|---|---|---|---|
| −1 | 0–4 | 1 | 0.1 | 0.083 | 0.0625 |
| −1 | 0–4 | 2 | 0.4 | 0.333 | 0.25 |
| −1.5 | 0–4 | 2 | 0.4 | 0.333 | 0.25 |

`eec_terms_example.csv` and `default_eec_terms()` ([basis_functions.h:395](basis_functions.h#L395)) have 5 more terms, with $A = -0.5$.

## Subjet $p_{\mathrm{T}}$ moments

$$g = \sum_{\mathrm{subjets\ at}\ R} \left(\frac{p_{\mathrm{T,subjet}}}{\mathrm{norm}}\right)^{n}$$

`SubjetMomentBasisFunction` ([basis_functions.h:331](basis_functions.h#L331)).

- Subjets: inclusive C/A subjets of radius $R$, reclustered from all constituents with FastJet (`--subjet-source fastjet`, [subjet_basis.h:138](subjet_basis.h#L138)), E-scheme.
- No cuts on the subjets (no minimum $p_{\mathrm{T}}$, no distance to the jet axis).
- $R$ is not scaled with $\mathrm{norm}$, and must be a multiple of 0.01.

[subjet_basis.csv](subjet_basis.csv) (`R,n`), 24 terms: $R = 0.10, 0.20$, each with $n = 1, \dots, 12$.

## Where it is set and used

| file | role |
|---|---|
| [subjet_basis.csv](subjet_basis.csv), [eec_basis.csv](eec_basis.csv) | the terms, shared by all bins |
| `driveBins*.C` | pass both files to `startBasis()` (`subjetTermsFile`, `eecTermsFile`) |
| [startBasis.C:315](startBasis.C#L315) | writes `Unbiasing.BinCenter`, `Unbiasing.SubjetTermsFile`, `Unbiasing.EECTermsFile` to `unbiasing_config_<bin>_<tag>.env` |
| [unbias_weights.cc:614](unbias_weights.cc#L614) | reads the config and both CSV files, scales $E$ and $\Delta R_{\min}$ |
| [basis_functions.h:634](basis_functions.h#L634) | `build_basis`: EEC terms, then subjet moments by radius |
| [unbias_weights.cc:351](unbias_weights.cc#L351) | per jet: reclusters the subjets, builds the EEC pairs, evaluates the basis |
| `plot_unbias_weights.cc`, `plot_mpl.py` | plot the stored $g_k$ |

`unbias_weights` overrides: `--subjet-terms <csv>`; `--subjet-radii` / `--subjet-R` with `--subjet-powers` (radii × powers); `--basis-eec off`. A config with `Unbiasing.SubjetRadii` instead of `Unbiasing.SubjetTermsFile` (older `startBasis.C`) pairs those radii with `--subjet-powers` (default $1, \dots, 12$).
