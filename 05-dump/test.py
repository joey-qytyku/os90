def int_to_base_string(number, base):
    digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    result = ""

    if number == 0:
        return "0"

    while number > 0:
        remainder = number % base
        result = digits[remainder] + result
        number //= base

    return result

for x in range(2,37):
    s = int_to_base_string(0xFFFFFFFFFFFFFFFF, x)
    print(f"\\x{len(s):02x}{s}")
