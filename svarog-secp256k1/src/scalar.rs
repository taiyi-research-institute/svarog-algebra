use curve_abstract::{self as abs, TrCurve};
use rand::{TryRng, rngs::SysRng};
use rug::Integer;
use secp256k1_sys::{self as ffi, CPtr};
use serde::{Deserialize, Serialize};

use crate::Secp256k1;

#[derive(Clone, Debug, Default)]
pub struct Scalar(pub(crate) [u8; 32]);

impl Scalar {
    /// Convert to internal C scalar representation (4×u64, native endian).
    pub(crate) fn to_cscalar(&self) -> ffi::CScalar {
        cscalar_from_bytes(&self.0).0
    }
}

fn cscalar_from_bytes(bytes: &[u8; 32]) -> (ffi::CScalar, bool) {
    let mut scalar = ffi::CScalar { d: [0; 4] };
    let mut overflow = 0;
    unsafe { ffi::svarog_scalar_set_b32(&mut scalar, bytes.as_ptr(), &mut overflow) };
    (scalar, overflow != 0)
}

fn sample_uniform(mut fill: impl FnMut(&mut [u8; 32])) -> Scalar {
    let mut bytes = [0u8; 32];
    loop {
        fill(&mut bytes);
        let (_, overflow) = cscalar_from_bytes(&bytes);
        if !overflow {
            return Scalar(bytes);
        }
    }
}

impl abs::TrScalar<Secp256k1> for Scalar {
    #[inline]
    fn new(x: i64) -> Scalar {
        if x == 0 {
            Secp256k1::zero().clone()
        } else if x == 1 {
            Secp256k1::one().clone()
        } else if x >= 0 {
            let mut num = [0u8; 32];
            num[24..].copy_from_slice(&x.to_be_bytes());
            Self(num)
        } else {
            let mut num = [0u8; 32];
            num[24..].copy_from_slice(&(-x).to_be_bytes());
            Self(num).neg()
        }
    }

    /// Sample uniformly from the scalar field using the OS RNG.
    /// `ThreadRng` caches a ChaCha12 state per thread and is NOT reseeded on
    /// `fork(2)`, so a forked child would replay the parent's scalars --
    /// fatal for ECDSA nonces. `SysRng` is fork-safe.
    fn new_rand() -> Self {
        sample_uniform(|bytes| {
            SysRng
                .try_fill_bytes(bytes)
                .expect("OS random number generator failure")
        })
    }

    // Reduce the least significant 32 bytes of the big-endian input modulo the group order.
    fn new_from_bytes(buf: &[u8]) -> Self {
        let mut num = [0u8; 32];
        let len = buf.len().min(32);
        num[32 - len..].copy_from_slice(&buf[buf.len() - len..]);
        let (reduced, _) = cscalar_from_bytes(&num);
        unsafe { ffi::svarog_scalar_get_b32(num.as_mut_ptr(), &reduced) };
        Scalar(num)
    }

    fn to_bytes(&self) -> Vec<u8> {
        self.0.to_vec()
    }

    #[inline]
    fn new_from_int(x: impl Into<rug::Integer>) -> Self {
        let x: Integer = x.into();
        let x = x.modulo(Secp256k1::curve_order());
        let buf = x.to_digits::<u8>(rug::integer::Order::Msf);
        Self::new_from_bytes(&buf)
    }

    #[inline]
    fn to_int(&self) -> rug::Integer {
        let buf = self.to_bytes();

        rug::Integer::from_digits(&buf, rug::integer::Order::Msf)
    }

    #[inline]
    fn add(&self, other: &Self) -> Self {
        let lhs = self.to_cscalar();
        let rhs = other.to_cscalar();
        let mut sum = ffi::CScalar { d: [0; 4] };
        let mut bytes = [0u8; 32];
        unsafe {
            // The return value reports modular reduction. The sum is valid in either case.
            ffi::svarog_scalar_add(&mut sum, &lhs, &rhs);
            ffi::svarog_scalar_get_b32(bytes.as_mut_ptr(), &sum);
        }
        Self(bytes)
    }

    #[inline]
    /// $$-x = \mathtt{ord} - x$$.
    fn neg(&self) -> Self {
        let mut x = self.clone();
        let success = unsafe {
            ffi::secp256k1_ec_seckey_negate(ffi::secp256k1_context_no_precomp, x.as_mut_c_ptr())
        };
        if success != 1 {
            if self == Secp256k1::zero() {
                return Secp256k1::zero().clone();
            }
            assert_eq!(success, 1);
        }
        x
    }

    #[inline]
    fn sub(&self, other: &Self) -> Self {
        self.add(&other.neg())
    }

    #[inline]
    fn mul(&self, other: &Self) -> Self {
        let mut x = self.clone();

        let success = unsafe {
            ffi::secp256k1_ec_seckey_tweak_mul(
                ffi::secp256k1_context_no_precomp,
                x.as_mut_c_ptr(),
                other.as_c_ptr(),
            )
        };
        if success != 1 {
            if self == Secp256k1::zero() || other == Secp256k1::zero() {
                return Secp256k1::zero().clone();
            }
            assert_eq!(success, 1);
        }
        x
    }

    /// Invert in constant time, mapping zero to zero.
    #[inline]
    fn inv_ct(&self) -> Self {
        let mut x = self.clone();
        unsafe { ffi::svarog_scalar_inverse_b32(x.as_mut_c_ptr()) };
        x
    }

    /// Compute $$x^{-1} \pmod n$$ (variable-time).
    #[inline]
    fn inv_vt(&self) -> Scalar {
        if self == Secp256k1::zero() {
            return Secp256k1::zero().clone();
        }
        let mut x = self.clone();
        let success = unsafe { ffi::svarog_seckey_inverse(x.as_mut_c_ptr()) };
        assert_eq!(success, 1);
        x
    }
}

impl Serialize for Scalar {
    fn serialize<S>(&self, serializer: S) -> Result<S::Ok, S::Error>
    where
        S: serde::Serializer,
    {
        self.0.serialize(serializer)
    }
}

impl<'de> Deserialize<'de> for Scalar {
    fn deserialize<D>(deserializer: D) -> Result<Self, D::Error>
    where
        D: serde::Deserializer<'de>,
    {
        let inner: [u8; 32] = <[u8; 32]>::deserialize(deserializer)?;
        if inner.as_ref() >= Secp256k1::curve_order_bytes() {
            Err(serde::de::Error::custom("buf >= curve_order"))
        } else {
            Ok(Scalar(inner))
        }
    }
}

impl PartialEq for Scalar {
    /// This implementation is designed to be constant time to help prevent side channel attacks.
    #[inline]
    fn eq(&self, other: &Self) -> bool {
        let accum = self
            .0
            .iter()
            .zip(&other.0)
            .fold(0, |accum, (a, b)| accum | (a ^ b));
        unsafe { core::ptr::read_volatile(&accum) == 0 }
    }
}

impl Eq for Scalar {}

impl secp256k1_sys::CPtr for Scalar {
    type Target = u8;

    fn as_c_ptr(&self) -> *const Self::Target {
        let Scalar(dat) = self;
        dat.as_ptr()
    }

    fn as_mut_c_ptr(&mut self) -> *mut Self::Target {
        let &mut Scalar(ref mut dat) = self;
        dat.as_mut_ptr()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn uniform_sampler_retries_out_of_range_and_accepts_both_endpoints() {
        let order: [u8; 32] = Secp256k1::curve_order_bytes().try_into().unwrap();
        let mut last = order;
        last[31] -= 1;
        for accepted in [[0u8; 32], last] {
            let mut draws = [order, [0xff; 32], accepted].into_iter();
            let scalar = sample_uniform(|bytes| *bytes = draws.next().unwrap());
            assert_eq!(scalar.0, accepted);
            assert!(draws.next().is_none());
        }
    }
}
