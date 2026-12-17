// Lowering probe only; not a substitute for the real official crate and flags.
#[no_mangle]
pub extern "C" fn q20_probe_powi2(x: f64) -> f64 { x.powi(2) }
#[no_mangle]
pub extern "C" fn q20_probe_sqrt(x: f64) -> f64 { x.sqrt() }
