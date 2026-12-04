use std::fmt::Debug;

use rug::Integer;
use serde::{Deserialize, Serialize};

pub trait TrCurve: Sized {
    type PointT: TrPoint<Self> + Default;
    type ScalarT: TrScalar<Self> + Default;

    fn curve_order_bytes() -> &'static [u8];
    fn curve_order() -> &'static Integer;
    fn field_order_bytes() -> &'static [u8];
    fn field_order() -> &'static Integer;
    fn generator() -> &'static Self::PointT;
    fn identity() -> &'static Self::PointT;
    fn zero() -> &'static Self::ScalarT;
    fn one() -> &'static Self::ScalarT;
}

#[rustfmt::skip]
pub trait TrScalar<C: TrCurve>: 
    Clone + Debug + PartialEq + Eq + Send + Sync +
    Serialize + for<'de> Deserialize<'de>
{
    fn new(n: i64) -> Self;
    fn new_rand() -> Self;
    fn new_from_bytes(buf: &[u8]) -> Self;
    fn to_bytes(&self) -> Vec<u8>;
    fn new_from_int(x: impl Into<Integer>) -> Self;
    fn to_int(&self) -> Integer;

    fn add(&self, other: &Self) -> Self;
    fn neg(&self) -> Self;
    fn sub(&self, other: &Self) -> Self;
    fn mul(&self, other: &Self) -> Self;
    /// Invert a secret scalar in constant time, mapping zero to zero.
    /// Each backend must provide its own constant-time implementation.
    fn inv_ct(&self) -> Self;
    /// Invert a public scalar. Execution time may depend on its value.
    fn inv_vt(&self) -> Self;
}

#[rustfmt::skip]
pub trait TrPoint<C: TrCurve>:
    Clone + Debug + PartialEq + Eq + Send + Sync +
    Serialize + for<'de> Deserialize<'de>
{
    fn new_from_bytes(buf: &[u8]) -> Result<Self, &str>;
    fn to_bytes(&self) -> Vec<u8>;
    fn to_bytes_long(&self) -> Vec<u8>;
    
    fn add(&self, other: &Self) -> Self;
    fn sum(points: &[&Self]) -> Self;
    fn neg(&self) -> Self;
    fn sub(&self, other: &Self) -> Self;
    fn add_gx(&self, x: &C::ScalarT) -> Self;
    fn sub_gx(&self, x: &C::ScalarT) -> Self;
    fn new_gx(x: &C::ScalarT) -> Self;
    fn mul_x(&self, x: &C::ScalarT) -> Self;
}

#[allow(async_fn_in_trait)]
pub trait TrMessenger: Send {
    type Err: std::error::Error + Send + Sync + 'static;

    fn register_send<T>(
        &mut self,
        val: &T,
        sid: &str,
        topic: &str,
        src: usize,
        dst: usize,
        seq: usize,
    ) -> &mut Self
    where
        T: Serialize + for<'de> Deserialize<'de> + Clone + Send + Sync + 'static;

    fn register_recv<T>(
        &mut self,
        out: &mut T,
        sid: &str,
        topic: &str,
        src: usize,
        dst: usize,
        seq: usize,
    ) -> &mut Self
    where
        T: Serialize + for<'de> Deserialize<'de> + Clone + Send + Sync + 'static;

    async fn exchange(&mut self) -> Result<(), Self::Err>;
}
