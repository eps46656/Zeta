import beartype
import random


@beartype.beartype
def choose_fine_group_num(
    width0: int,
    width1: int,
    force_set_lowest_bit: bool,
    force_set_highest_bit: bool,
) -> int:
    assert 0 <= width0
    assert 0 <= width1

    assert int(force_set_lowest_bit) + int(force_set_highest_bit) <= width1
    assert 2 <= width0 + width1

    ones = random.sample(
        range(
            int(force_set_lowest_bit),
            width0 + width1 - int(force_set_highest_bit)
        ), width1 - int(force_set_lowest_bit) - int(force_set_highest_bit)
    )

    if force_set_lowest_bit:
        ones.append(0)

    if force_set_highest_bit:
        ones.append(width0 + width1 - 1)

    ret = sum(1 << i for i in ones)

    return ret


@beartype.beartype
def choose_fine_num(
    width: int,
    group_width: int = 8,
) -> int:
    assert 16 <= width
    assert 4 <= group_width

    ret = 0

    force_nxt_is_odd = True
    force_nxt_is_odd_threshold = 1 << (group_width // 2)

    for i in range(0, width, group_width):
        cur_group_width = min(group_width, width - i)

        cur_width0 = cur_group_width // 2
        cur_width1 = cur_group_width - cur_width0
        cur_lowest_bit_is_one = force_nxt_is_odd
        cur_highest_bit_is_one = (i + cur_group_width == width)

        if cur_width1 < int(cur_lowest_bit_is_one) + int(cur_highest_bit_is_one):
            cur_lowest_bit_is_one = False

        group = choose_fine_group_num(
            cur_width0,
            cur_width1,
            cur_lowest_bit_is_one,
            cur_highest_bit_is_one,
        )

        ret |= group << i

        force_nxt_is_odd = group < force_nxt_is_odd_threshold

    return ret


@beartype.beartype
def evaluate_multiplier(
    multiplier: int,
    width: int,
    sample_count: int = 1 << 16,
) -> float:
    assert 0 <= multiplier
    assert multiplier & 1
    assert 2 <= width
    assert 1 <= sample_count

    mask = (1 << width) - 1

    row_errors = []

    for i in range(width - 1):
        input_bit = 1 << i
        flip_count = [0] * (width - i - 1)

        for _ in range(sample_count):
            x = random.getrandbits(width)

            y0 = (multiplier * x) & mask
            y1 = (multiplier * (x ^ input_bit)) & mask

            diff = y0 ^ y1

            for j in range(i + 1, width):
                flip_count[j - i - 1] += (diff >> j) & 1

        row_error = 0.0

        for count in flip_count:
            probability = count / sample_count
            row_error += (probability - 0.5) ** 2

        row_errors.append(row_error / (width - i - 1))

    return sum(row_errors) / len(row_errors)


@beartype.beartype
def generate_complex_integral(
    one_ths: list[int],
    th_scale: int,
    neutral_level: int,
    width: int,
) -> int:
    n = len(one_ths)

    assert 0 <= neutral_level
    assert neutral_level < n

    assert 1 <= th_scale

    for one_th in one_ths:
        assert 0 <= one_th
        assert one_th <= th_scale

    assert 0 <= width

    ret = 0

    level = neutral_level

    for i in range(width):
        one_th = one_ths[level]

        ret *= 2

        if random.randint(0, th_scale - 1) < one_th:
            ret += 1

            if level + 1 < n:
                level += 1
        else:

            if 0 < level:
                level -= 1

    return ret


@beartype.beartype
def main1() -> None:
    for i in range(10):
        print(f"i={i}")

        val = choose_fine_num(64)

        print(f"{val:X} {val:b}")

        # err = evaluate_multiplier(val, 64)

        # print(f"err={err:.6f}")


@beartype.beartype
def main2() -> None:
    one_ths = [933, 841, 691, 500, 309, 159, 67]

    assert len(one_ths) % 2 == 1

    th_scale = 1000

    neutral_level = len(one_ths) // 2

    width = 64

    for i in range(10):
        print(f"i={i}")

        val = generate_complex_integral(
            one_ths, th_scale, neutral_level, width)

        print(f"{val:0>16X} {val:0>64b}")


if __name__ == "__main__":
    main2()


"""
level   0       1
-3      0       100
-2
-1
 0      50      50
+1
+2
+3      100     0
"""
