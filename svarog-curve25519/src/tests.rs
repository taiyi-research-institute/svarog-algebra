use curve_abstract::{TrPoint, TrScalar};

use crate::{Point, Scalar};

#[test]
fn scalar_inv_ct_preserves_zero_and_inverts_nonzero_values() {
    let zero = Scalar::new(0);
    assert_eq!(zero.inv_ct(), zero);

    let one = Scalar::new(1);
    for scalar in [one.clone(), Scalar::new(2), Scalar::new(-1)] {
        assert_eq!(scalar.mul(&scalar.inv_ct()), one);
    }
}

#[test]
#[allow(non_snake_case)]
fn test_sign_verify() {
    use std::io::{Seek, SeekFrom};

    use serde::{Deserialize, Serialize};
    use tempfile::tempfile;

    let m = Scalar::new(114514);

    // Alice keygen
    let x = Scalar::new_rand();
    let Q = Point::new_gx(&x);
    let r = Scalar::new_rand();
    let R = Point::new_gx(&r);
    let s = r.add(&m.mul(&x));

    // Bob verify
    let sG = Point::new_gx(&s);
    let right = R.add(&Q.mul_x(&m));
    assert_eq!(sG, right);

    // test serde
    #[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
    struct Signature(Point, Scalar);

    let sig = Signature(R, s);
    let mut file = tempfile().unwrap();
    ciborium::into_writer(&sig, &file).unwrap();
    file.seek(SeekFrom::Start(0)).unwrap();
    let sig2: Signature = ciborium::from_reader(&file).unwrap();
    assert_eq!(sig, sig2);
}

#[test]
fn test_fromto_bytes() {
    let x = Scalar::new_rand();
    let b = x.to_bytes();
    assert_eq!(b.len(), 32);
    let y = Scalar::new_from_bytes(&b);
    assert_eq!(x, y);
}
