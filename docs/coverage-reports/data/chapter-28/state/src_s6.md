## 6. What is NOT checked

The behaviours below are HLDB model conventions or out of scope, so no test and no finding treats them as failures.

| Behavior | Where seen | Why it is not a failure |
|---|---|---|
| Run-time behaviour and values: truth tables, z and the L and H results, strength resolution and reduction, wired logic, charge storage and decay, and which delay applies to which transition | The Not tested rows of section 1 that say run-time behaviour, in 28.3.2 to 28.16.2.2 | Only a simulator shows them; the tests check the definition model and HLC's diagnostics |
| A gate array is a GateArray that holds its Range and one Gate; a gate without a range is a Gate; switches are SwitchTran objects | r21 dump lines 756-923, r01 | How the model groups the instances of an array is HLC's choice; the range, the keyword (vpiPrimType), the strengths, the delays and the terminals are all held |
| Strengths and delays are held as written: a gate without a strength gets vpiStrength0 and vpiStrength1 strong, a pullup or pulldown without one gets pull, and the strength0 of a pullup (which the standard says is ignored) is kept | r01 dump lines 152-153, r02 `pullup (strong0, pull1) g11 (o);` | The model keeps every source value; ignoring the value is a run-time effect |
| Delays are held as constants or as `Operation` objects with vpiOpType min:typ:max (38); a net or trireg delay sits in a DelayTerm | r13, r36, r42 | The values and their positions are kept; time-unit scaling belongs only to the elaborated model |
| Which bits of a part-selected port reach which instance of an array, with the LSB on the right-hand index | r21 line 12, r44 | Per-instance connections exist only in the elaborated model; the status in section 1 is UNVERIFIED |
| The resolved net type of an interconnect net | ResolvedNetTypeIsWire in {I} | The case runs only when the model is elaborated (section 7) |
| `[NTE:CP5810] 1:20: Implicit port type (wire) for "q".` | r44, the port `output q` of the helper module DFF | A note on the implicit net type of an ANSI port without a type, not a clause 28 rule (OBS-2 covers the notes on ports that declare `wire`) |
| The one `.sv` file of each repro also holds helper declarations (nets, modules) that the clause does not discuss | All repros | They only give the instances something to connect to |
