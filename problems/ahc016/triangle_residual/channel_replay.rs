// An independent replay of the published AHC016 channel, for verifying that a
// paired test really gave the solvers identical received graphs. Use the same
// ChaCha20 and shuffle dependency versions that the official test kit pins.
use rand::{prelude::SliceRandom, Rng, SeedableRng};
use rand_chacha::ChaCha20Rng;
use std::env;
use std::fs;

fn index(n: usize, mut a: usize, mut b: usize) -> usize {
    if a > b { std::mem::swap(&mut a, &mut b); }
    a * (2*n-a-1)/2 + (b-a-1)
}
fn main() {
    let args: Vec<_> = env::args().collect();
    assert_eq!(args.len(), 3);
    let input = fs::read_to_string(&args[1]).unwrap();
    let trace = fs::read_to_string(&args[2]).unwrap();
    let mut stream = input.split_whitespace();
    let m: usize = stream.next().unwrap().parse().unwrap();
    let eps: f64 = stream.next().unwrap().parse().unwrap();
    let labels: Vec<usize> = stream.by_ref().take(100).map(|s| s.parse().unwrap()).collect();
    let seed: u64 = stream.next().unwrap().parse().unwrap();
    assert_eq!(stream.next(), None);
    let mut out = trace.split_whitespace();
    let n: usize = out.next().unwrap().parse().unwrap();
    let words: Vec<&[u8]> = out.by_ref().take(m).map(|s| s.as_bytes()).collect();
    let mut rng = ChaCha20Rng::seed_from_u64(seed);
    let mut hash: u64 = 1469598103934665603;
    for label in labels {
        let mut order: Vec<usize> = (0..n).collect();
        order.shuffle(&mut rng);
        for i in 0..n {
            for j in (i+1)..n {
                let char_at = words[label][index(n, order[i], order[j])];
                let y = char_at ^ u8::from(rng.gen_bool(eps));
                hash = (hash ^ (y as u64)).wrapping_mul(1099511628211);
            }
        }
    }
    println!("{}", hash);
}

