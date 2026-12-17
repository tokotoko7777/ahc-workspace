// Link to the unmodified official package. This is just an artificial output reader.
use std::{env, fs, process};
use tools::{compute_score_details, parse_input, parse_output, State};

fn run() -> Result<(), String> {
    let args: Vec<_> = env::args().collect();
    if args.len()!=3 { return Err("usage: q20-official-check INPUT OUTPUT".to_string()); }
    let inp=fs::read_to_string(&args[1]).map_err(|e| e.to_string())?;
    let raw=fs::read_to_string(&args[2]).map_err(|e| e.to_string())?;
    let spec=parse_input(&inp);
    let out=parse_output(&spec, &raw)?;
    if out.out.len()>=40 {
        let mut check=State::new(&out);
        for entry in out.out.iter().take(40) { check.apply(&spec,*entry)?; }
        println!("T40_VOL {:016x}",check.vols[check.ids[0][0]].to_bits());
    }
    let (cost, err, check)=compute_score_details(&spec,&out,out.out.len());
    if !err.is_empty() {return Err(err);}
    println!("RESULT {} {} {} {} {:016x}",cost,check.V,check.delivered.len(),out.out.len(),
             (1e4_f64*check.E).to_bits());
    if let Some(p)=check.delivered.get(1) {
        println!("SECOND_CMY {:016x} {:016x} {:016x}",p[0].to_bits(),p[1].to_bits(),p[2].to_bits());
    }
    Ok(())
}

fn main() {
    if let Err(e)=run() { eprintln!("OFFICIAL_ERROR {}",e);process::exit(2); }
}
