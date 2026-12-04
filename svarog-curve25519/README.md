# svarog-curve25519

Curve25519 arithmetic implementing the curve-abstract traits.

Version 0.2 uses curve25519-dalek 5.1 and handles zero in constant time in
`Scalar::inv_ct()`. Code that accesses the public fields of `Scalar` or `Point`
directly must use matching Dalek 5 types when upgrading from 0.1.

Source and release instructions: [svarog-algebra](https://github.com/taiyi-research-institute/svarog-algebra).

Licensed under either [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option.
