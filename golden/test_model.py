# Unit tests for the independent Python golden model (golden/model.py).
# Uses exact equality, hand-computed vectors, and algebraic properties.
from __future__ import annotations

import numpy as np
from model import (
    LayerParams,
    infer,
    mac_tile,
    post_process,
    sat8,
    shift_arith_floor,
)


def test_sat8_bounds():
    assert sat8(127) == 127
    assert sat8(128) == 127
    assert sat8(129) == 127
    assert sat8(-128) == -128
    assert sat8(-129) == -128
    assert sat8(-130) == -128
    assert sat8(0) == 0
    assert sat8(1) == 1
    assert sat8(-1) == -1


def test_shift_floor_toward_negative_infinity():
    assert shift_arith_floor(5, 1) == 2        # 2.5 -> 2
    assert shift_arith_floor(-5, 1) == -3      # -2.5 -> -3 (floor)
    assert shift_arith_floor(8, 3) == 1
    assert shift_arith_floor(-8, 3) == -1      # -1.0 -> -1
    assert shift_arith_floor(-9, 3) == -2      # -1.125 -> -2 (floor)
    assert shift_arith_floor(0, 5) == 0
    assert shift_arith_floor(-1, 0) == -1


def test_post_process():
    # normal path
    assert post_process(100, 10, 1) == 55   # (100+10)>>1 = 55
    # ReLU kills negative
    assert post_process(-200, 0, 2) == 0
    # saturate to +127
    assert post_process(500, 0, 0) == 127
    # saturate to -128 then ReLU -> 0
    assert post_process(-500, 0, 0) == 0
    # bias then negative -> ReLU to 0
    assert post_process(10, -50, 0) == 0


def test_mac_tile_hand_computed():
    x = np.array([1, -2, 3, -4], dtype=np.int8)
    w = np.array([[1, 2, 3, 4],
                  [-1, -2, -3, -4]], dtype=np.int8)
    acc = mac_tile(x, w)
    expected = np.array([1*1 + (-2)*2 + 3*3 + (-4)*4,
                         1*(-1) + (-2)*(-2) + 3*(-3) + (-4)*(-4)],
                        dtype=np.int32)
    assert np.array_equal(acc, expected)
    assert acc.dtype == np.int32


def test_mac_tile_accumulate_preserves():
    x = np.array([1, 2, 3, 4], dtype=np.int8)
    w = np.array([[1, 1, 1, 1]], dtype=np.int8)
    acc = mac_tile(x, w)
    assert acc[0] == 10
    acc2 = mac_tile(x, w, acc=acc)
    assert acc2[0] == 20


def test_tile_order_commutativity():
    rng = np.random.default_rng(7)
    K = 20
    N = 5
    x = rng.integers(-128, 128, size=K, dtype=np.int8)
    w = rng.integers(-128, 128, size=(N, K), dtype=np.int8)
    full = mac_tile(x, w)
    acc_a = mac_tile(x[: K // 2], w[:, : K // 2])
    acc_b = mac_tile(x[K // 2:], w[:, K // 2:])
    assert np.array_equal(acc_a + acc_b, full)


def test_infer_hand_computed_single_output():
    # One image, one output: dot product exact
    x = np.array([[1, 2, 3, 4]], dtype=np.int8)  # (1, 4)
    w = np.array([[1, 0, 0, 0],
                  [0, 1, 0, 0],
                  [0, 0, 1, 0],
                  [0, 0, 0, 1]], dtype=np.int8)  # (4, 4)
    bias = np.array([0, 0, 0, 0], dtype=np.int32)
    params = [LayerParams(weights=w, bias=bias, shift=0),
              LayerParams(weights=np.eye(4, dtype=np.int8),
                          bias=np.zeros(4, dtype=np.int32), shift=0)]
    logits, preds = infer(x, params)
    # layer1: acc = x (identity), shift 0, relu, clip -> [1,2,3,4]
    # layer2: identity again -> logits = [1,2,3,4], pred = 3
    assert np.array_equal(preds, np.array([3]))
    assert np.array_equal(logits[0], np.array([1, 2, 3, 4]))


def test_infer_saturation_propagates():
    # Large values saturate at layer1 int8 feed into layer2
    x = np.array([[100, 100, 100, 100]], dtype=np.int8)
    w = np.array([[10, 10, 10, 10]], dtype=np.int8)  # (1,4)
    bias = np.array([0], dtype=np.int32)
    params = [LayerParams(weights=w, bias=bias, shift=0),
              LayerParams(weights=np.ones((1, 1), dtype=np.int8),
                          bias=np.zeros(1, dtype=np.int32), shift=0)]
    logits, _preds = infer(x, params)
    # layer1 acc = 4000 -> shift 0 -> relu -> clip to 127
    # layer2 acc = 127*1 = 127 -> logit 127
    assert logits[0][0] == 127


def test_infer_shapes_and_types():
    rng = np.random.default_rng(3)
    images = rng.integers(-128, 128, size=(8, 784), dtype=np.int8)
    rng.integers(0, 10, size=8)
    w1 = rng.integers(-128, 128, size=(16, 784), dtype=np.int8)
    b1 = np.zeros(16, dtype=np.int32)
    w2 = rng.integers(-128, 128, size=(10, 16), dtype=np.int8)
    b2 = np.zeros(10, dtype=np.int32)
    params = [LayerParams(weights=w1, bias=b1, shift=2),
              LayerParams(weights=w2, bias=b2, shift=1)]
    {"n": len(images)}  # placeholder to exercise reference path
    logits, preds = infer(images, params)
    assert logits.shape == (8, 10)
    assert preds.shape == (8,)
    assert preds.dtype == np.int64
    assert logits.dtype == np.int32


if __name__ == "__main__":
    test_sat8_bounds()
    test_shift_floor_toward_negative_infinity()
    test_post_process()
    test_mac_tile_hand_computed()
    test_mac_tile_accumulate_preserves()
    test_tile_order_commutativity()
    test_infer_hand_computed_single_output()
    test_infer_saturation_propagates()
    test_infer_shapes_and_types()
    print("golden model unit tests: ALL PASS")
