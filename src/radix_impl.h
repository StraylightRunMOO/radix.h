#ifdef __cplusplus
extern "C" {
#endif

static bool radix_digit(char c) { return c >= '0' && c <= '9'; }

radix_status radix_scan(const char *s, size_t n, radix_decimal *out) {
    radix_decimal d = {0};
    uint64_t acc = 0, normalized = 0;
    size_t i = 0, digits = 0, significant = 0, trailing = 0, fractional = 0;
    int32_t exp = 0;
    bool dot = false, wide = false, normalized_wide = false, exp_negative = false;
    bool exponent_exact = true;
    if (!s || !out || n == 0) return RADIX_INVALID;
    d.text = s;
    if (s[i] == '+' || s[i] == '-') d.negative = s[i++] == '-';
    while (i < n) {
        unsigned digit;
        if (s[i] == '.' && !dot) {
            if (i == RADIX_MAX_TOKEN) return RADIX_LIMIT;
            dot = true;
            ++i;
            continue;
        }
        if (!radix_digit(s[i])) break;
        if (i == RADIX_MAX_TOKEN) return RADIX_LIMIT;
        digit = (unsigned)(s[i++] - '0');
        ++digits;
        if (dot) ++fractional;
        if (significant || digit) {
            ++significant;
            if (!wide) {
                if (acc > (UINT64_MAX - digit) / 10u) wide = true;
                else acc = acc * 10u + digit;
            }
            if (digit) {
                trailing = 0;
                normalized = acc;
                normalized_wide = wide;
            } else ++trailing;
        }
    }
    if (!digits) return RADIX_INVALID;
    if (i < n && (s[i] == 'e' || s[i] == 'E')) {
        if (i == RADIX_MAX_TOKEN) return RADIX_LIMIT;
        ++i;
        if (i < n && (s[i] == '+' || s[i] == '-')) {
            if (i == RADIX_MAX_TOKEN) return RADIX_LIMIT;
            exp_negative = s[i++] == '-';
        }
        if (i == n || !radix_digit(s[i])) return RADIX_INVALID;
        while (i < n && radix_digit(s[i])) {
            int32_t digit;
            if (i == RADIX_MAX_TOKEN) return RADIX_LIMIT;
            digit = (int32_t)(s[i++] - '0');
            if (exponent_exact) {
                if (exp > (INT32_C(1000000) - digit) / 10) {
                    exponent_exact = false;
                    exp = INT32_C(1000000);
                } else exp = exp * 10 + digit;
            }
        }
    }
    d.length = i;
    d.zero = significant == 0;
    d.significant_digits = significant - trailing;
    d.fits_u64 = !normalized_wide;
    d.significand = normalized_wide ? 0 : normalized;
    d.exponent_exact = d.zero || exponent_exact;
    d.exponent10 = d.zero ? 0 : (exp_negative ? -exp : exp) -
        (int32_t)fractional + (int32_t)trailing;
    *out = d;
    return RADIX_OK;
}

radix_status radix_scan_full(const char *s, size_t n, radix_decimal *out) {
    radix_decimal d;
    radix_status st;
    if (!out) return RADIX_INVALID;
    st = radix_scan(s, n, &d);
    if (st != RADIX_OK) return st;
    if (d.length != n) return RADIX_TRAILING;
    *out = d;
    return RADIX_OK;
}

static bool radix_descriptor_valid(const radix_decimal *d) {
    return d && d->text && d->length && d->length <= RADIX_MAX_TOKEN;
}

/* Classify orders of magnitude that are certainly outside either format.
 * This also bypasses the backend for a nonzero absurd exponent. */
static int radix_magnitude(const radix_decimal *d) {
    return d->exponent10 + (int)d->significant_digits - 1;
}

radix_status radix_decimal_f64(const radix_decimal *d, double *out) {
    double v;
    radix_backend_ffc_result r;
    const char *s;
    if (!out || !radix_descriptor_valid(d)) return RADIX_INVALID;
    if (d->zero) { *out = d->negative ? -0.0 : 0.0; return RADIX_OK; }
    if (radix_magnitude(d) > 308) {
        *out = d->negative ? -INFINITY : INFINITY; return RADIX_OVERFLOW;
    }
    if (radix_magnitude(d) < -324) {
        *out = d->negative ? -0.0 : 0.0; return RADIX_UNDERFLOW;
    }
    s = d->text + (d->text[0] == '+');
    r = radix_backend_ffc_from_chars_double(s, d->text + d->length, &v);
    if (r.ptr != d->text + d->length || r.outcome == RADIX_BACKEND_FFC_OUTCOME_INVALID_INPUT)
        return RADIX_BACKEND;
    if (isinf(v)) { *out = v; return RADIX_OVERFLOW; }
    if (v == 0.0) { *out = v; return RADIX_UNDERFLOW; }
    if (r.outcome != RADIX_BACKEND_FFC_OUTCOME_OK) return RADIX_BACKEND;
    *out = v;
    return RADIX_OK;
}

radix_status radix_decimal_f32(const radix_decimal *d, float *out) {
    float v;
    radix_backend_ffc_result r;
    const char *s;
    if (!out || !radix_descriptor_valid(d)) return RADIX_INVALID;
    if (d->zero) { *out = d->negative ? -0.0f : 0.0f; return RADIX_OK; }
    if (radix_magnitude(d) > 38) {
        *out = d->negative ? -INFINITY : INFINITY; return RADIX_OVERFLOW;
    }
    if (radix_magnitude(d) < -46) {
        *out = d->negative ? -0.0f : 0.0f; return RADIX_UNDERFLOW;
    }
    s = d->text + (d->text[0] == '+');
    r = radix_backend_ffc_from_chars_float(s, d->text + d->length, &v);
    if (r.ptr != d->text + d->length || r.outcome == RADIX_BACKEND_FFC_OUTCOME_INVALID_INPUT)
        return RADIX_BACKEND;
    if (isinf(v)) { *out = v; return RADIX_OVERFLOW; }
    if (v == 0.0f) { *out = v; return RADIX_UNDERFLOW; }
    if (r.outcome != RADIX_BACKEND_FFC_OUTCOME_OK) return RADIX_BACKEND;
    *out = v;
    return RADIX_OK;
}

radix_status radix_parse_f64(const char *s, size_t n, double *out) {
    radix_decimal d;
    radix_status st = radix_scan_full(s, n, &d);
    return st == RADIX_OK ? radix_decimal_f64(&d, out) : st;
}
radix_status radix_parse_f32(const char *s, size_t n, float *out) {
    radix_decimal d;
    radix_status st = radix_scan_full(s, n, &d);
    return st == RADIX_OK ? radix_decimal_f32(&d, out) : st;
}

radix_status radix_decimal_ratio(const radix_decimal *d, radix_ratio *out) {
    radix_ratio r;
    unsigned a, b;
    int32_t e;
    if (!out || !radix_descriptor_valid(d)) return RADIX_INVALID;
    if (!d->fits_u64 || !d->exponent_exact) return RADIX_LIMIT;
    r.numerator = d->significand;
    r.denominator = 1;
    r.negative = d->negative;
    e = d->exponent10;
    if (r.numerator == 0) { *out = r; return RADIX_OK; }
    if (e >= 0) {
        if (e > 19) return RADIX_LIMIT;
        while (e--) {
            if (r.numerator > UINT64_MAX / 10u) return RADIX_LIMIT;
            r.numerator *= 10u;
        }
    } else {
        /* Remove factors of 2 and 5 BEFORE forming the denominator. */
        if (e < -64) return RADIX_LIMIT;
        a = b = (unsigned)(-e);
        while (a && r.numerator % 2u == 0) { r.numerator /= 2u; --a; }
        while (b && r.numerator % 5u == 0) { r.numerator /= 5u; --b; }
        while (a--) {
            if (r.denominator > UINT64_MAX / 2u) return RADIX_LIMIT;
            r.denominator *= 2u;
        }
        while (b--) {
            if (r.denominator > UINT64_MAX / 5u) return RADIX_LIMIT;
            r.denominator *= 5u;
        }
    }
    *out = r;
    return RADIX_OK;
}

static int64_t radix_signed(uint64_t magnitude, bool neg) {
    if (!neg) return (int64_t)magnitude;
    return magnitude == (uint64_t)INT64_MAX + 1u ? INT64_MIN : -(int64_t)magnitude;
}

radix_status radix_decimal_q64(const radix_decimal *d, unsigned bits, int64_t *out) {
    radix_ratio r;
    radix_status st;
    uint64_t q, rem, limit;
    unsigned i;
    if (!out || bits > 63) return RADIX_INVALID;
    st = radix_decimal_ratio(d, &r);
    if (st != RADIX_OK) return st;
    q = r.numerator / r.denominator;
    rem = r.numerator % r.denominator;
    limit = (uint64_t)INT64_MAX + (uint64_t)r.negative;
    if (q > limit) return RADIX_OVERFLOW;
    for (i = 0; i < bits; ++i) {
        unsigned digit = rem >= r.denominator - rem;
        if (digit) rem -= r.denominator - rem;
        else rem += rem;
        if (q > (limit - digit) / 2u) return RADIX_OVERFLOW;
        q = q * 2u + digit;
    }
    if (rem > r.denominator - rem ||
        (rem == r.denominator - rem && (q & 1u))) {
        if (q == limit) return RADIX_OVERFLOW;
        ++q;
    }
    *out = radix_signed(q, r.negative);
    return RADIX_OK;
}

static radix_status radix_integer(const char *s, size_t n, unsigned base,
                                  bool allow_negative, uint64_t *out, bool *neg) {
    size_t i = 0;
    uint64_t v = 0, limit;
    bool negative = false, overflow = false;
    if (!s || !n || base < 2 || base > 36) return RADIX_INVALID;
    if (n > RADIX_MAX_TOKEN) return RADIX_LIMIT;
    if (s[i] == '+' || s[i] == '-') negative = s[i++] == '-';
    if (i == n || (negative && !allow_negative)) return RADIX_INVALID;
    limit = allow_negative ? (uint64_t)INT64_MAX + (uint64_t)negative : UINT64_MAX;
    for (; i < n; ++i) {
        unsigned digit;
        if (s[i] >= '0' && s[i] <= '9') digit = (unsigned)(s[i] - '0');
        else if (s[i] >= 'a' && s[i] <= 'z') digit = (unsigned)(s[i] - 'a') + 10u;
        else if (s[i] >= 'A' && s[i] <= 'Z') digit = (unsigned)(s[i] - 'A') + 10u;
        else return RADIX_INVALID;
        if (digit >= base) return RADIX_INVALID;
        if (!overflow) {
            if (v > (limit - digit) / base) overflow = true;
            else v = v * base + digit;
        }
    }
    if (overflow) return RADIX_OVERFLOW;
    *out = v;
    *neg = negative;
    return RADIX_OK;
}
radix_status radix_parse_u64(const char *s, size_t n, unsigned b, uint64_t *out) {
    bool neg;
    if (!out) return RADIX_INVALID;
    return radix_integer(s, n, b, false, out, &neg);
}
radix_status radix_parse_i64(const char *s, size_t n, unsigned b, int64_t *out) {
    uint64_t v;
    bool neg;
    radix_status st;
    if (!out) return RADIX_INVALID;
    st = radix_integer(s, n, b, true, &v, &neg);
    if (st == RADIX_OK) *out = radix_signed(v, neg);
    return st;
}

static radix_status radix_copy_format(const char *tmp, char *out, size_t cap, size_t *written) {
    size_t n = strlen(tmp);
    if (!out && cap) return RADIX_INVALID;
    if (written) *written = n;
    if (cap <= n) return RADIX_BUFFER;
    memcpy(out, tmp, n + 1u);
    return RADIX_OK;
}
radix_status radix_format_f32(float v, char *out, size_t cap, size_t *written) {
    char tmp[RADIX_FORMAT_CAP];
    if (!isfinite(v)) return RADIX_NONFINITE;
    radix_ryu_f2s_buffered(v, tmp);
    return radix_copy_format(tmp, out, cap, written);
}
radix_status radix_format_f64(double v, char *out, size_t cap, size_t *written) {
    char tmp[RADIX_FORMAT_CAP];
    if (!isfinite(v)) return RADIX_NONFINITE;
    radix_ryu_d2s_buffered(v, tmp);
    return radix_copy_format(tmp, out, cap, written);
}

const char *radix_status_string(radix_status st) {
    switch (st) {
        case RADIX_OK: return "OK";
        case RADIX_INVALID: return "invalid";
        case RADIX_TRAILING: return "trailing bytes";
        case RADIX_LIMIT: return "representation limit";
        case RADIX_OVERFLOW: return "overflow";
        case RADIX_UNDERFLOW: return "underflow to zero";
        case RADIX_BUFFER: return "insufficient buffer";
        case RADIX_NONFINITE: return "nonfinite";
        case RADIX_BACKEND: return "backend error";
        default: return "unknown";
    }
}

#ifdef __cplusplus
}
#endif
#endif /* RADIX_IMPLEMENTATION */
