// Ellipses as span lists, inscribed in a rectangle. All of this is hand written assembly in the original.
// The ellipse is stepped in quarters with a midpoint algorithm on integers: the first loop walks the flat
// part, where x changes on every step, the second one the steep part, where y does.
#include "chaos/graph/fill.h"

// width of the squared half axis: (height / width) squared times 65536 turns half the height into half the width
static __forceinline int SquaredHalfWidth(int p_width, int p_height, int p_halfHeight)
{
    unsigned int ratio = (unsigned int) (p_height << 16) / (unsigned int) p_width;
    unsigned int squaredRatio = (unsigned int) (((unsigned __int64) ratio * ratio) >> 16);

    return (unsigned int) ((p_halfHeight * p_halfHeight) << 16) / squaredRatio;
}

// error term of the second loop after p_rows steps of the first one, p_halfHeight lines are left
static __forceinline int SteepError(int p_rows, int p_halfHeight, int p_a, int p_b)
{
    return (p_rows + 1) * p_rows * (2 * p_a) + ((p_halfHeight - 2) * p_halfHeight + 1) * (2 * p_b) +
           (1 - 2 * p_b) * p_a;
}

static __forceinline void SetSpan(Span* p_span, int p_x, int p_length)
{
    p_span->m_x = p_x;
    p_span->m_length = p_length;
    p_span->m_flags = 0x20;
}

// one span for each line, p_spans needs as many entries as p_bounds has lines
// FUNCTION: RCRACERS 0x00447b54
void __cdecl BuildEllipseSpans(Span* p_spans, const Rect* p_bounds)
{
    int width = p_bounds->right - p_bounds->x + 1;
    int x = ((unsigned int) width >> 1) + p_bounds->x + (width & 1);
    int height = p_bounds->bottom - p_bounds->y + 1;
    int halfHeight = (unsigned int) height >> 1;
    int b = SquaredHalfWidth(width, height, halfHeight);
    int a = halfHeight * halfHeight;
    int error = (1 - b) * (2 * a) + b + (halfHeight - 1) * halfHeight * (2 * b);

    Span* top = p_spans;
    Span* bottom = p_spans + (height - 1);
    Span* last = bottom;
    int slopeY = halfHeight * b;
    int slopeX = 0;
    int length = (height & 1) - 1;
    int rows = 0;

    if (slopeY > slopeX) {
        do {
            if (error >= 0) {
                SetSpan(top, x, length);
                SetSpan(bottom, x, length);
                top->m_next = top + 1;
                top++;
                bottom--;
                bottom->m_next = bottom + 1;
                halfHeight--;
                slopeY -= b;
                error -= slopeY * 4;
            }

            x--;
            length += 2;
            rows++;
            error += 6 * a + slopeX * 4;
            slopeX += a;
        } while (slopeY > slopeX);
    }

    error = SteepError(rows, halfHeight, a, b);
    slopeY = halfHeight * (4 * b);
    slopeX = rows * (4 * a);

    do {
        SetSpan(top, x, length);
        SetSpan(bottom, x, length);
        top->m_next = top + 1;
        top++;
        bottom->m_next = bottom + 1;
        bottom--;

        if (error <= 0) {
            rows++;
            length += 2;
            x--;
            slopeX += 4 * a;
            error += slopeX;
        }

        error += 6 * b - slopeY;
        slopeY -= 4 * b;
    } while (--halfHeight >= 0);

    p_spans->m_flags = 0;
    last->m_next = 0;
}

// the outline: a left and a right span for each line, p_spans needs two entries for each line of p_bounds.
// The first half of the entries are the left spans, the second half the right ones.
// FUNCTION: RCRACERS 0x00447d28
void __cdecl BuildEllipseOutlineSpans(Span* p_spans, const Rect* p_bounds)
{
    int width = p_bounds->right - p_bounds->x + 1;
    int x = ((unsigned int) width >> 1) + p_bounds->x + (width & 1);
    int height = p_bounds->bottom - p_bounds->y + 1;
    int halfHeight = (unsigned int) height >> 1;
    int odd = height & 1;
    int b = SquaredHalfWidth(width, height, halfHeight);
    int a = halfHeight * halfHeight;
    int error = (1 - b) * (2 * a) + b + (halfHeight - 1) * halfHeight * (2 * b);

    Span* top = p_spans;
    Span* bottom = p_spans + (height - 1);
    Span* last = bottom + height;
    int slopeY = halfHeight * b;
    int slopeX = 0;
    int length = odd - 1;
    int rows = 0;

    top[height].m_x = x;
    bottom[height].m_x = x;
    bottom->m_flags = 0x20;
    top->m_flags = 0;
    top[height].m_flags = 0;
    bottom[height].m_flags = 0;

    if (slopeY > slopeX) {
        do {
            if (error >= 0) {
                top->m_x = x - rows;
                bottom->m_x = x - rows;
                top->m_length = length;
                bottom->m_length = length;
                top[height].m_length = length;
                bottom[height].m_length = length;
                top->m_next = &top[height];
                top[height].m_next = top + 1;
                top++;
                bottom->m_next = &bottom[height];
                bottom[height].m_next = bottom + 1;
                bottom--;
                top[height].m_x = x + rows + odd;
                bottom[height].m_x = x + rows + odd;
                top[height].m_flags = 0;
                bottom[height].m_flags = 0;
                top->m_flags = 0x20;
                bottom->m_flags = 0x20;
                halfHeight--;
                slopeY -= b;
                error -= slopeY * 4;
                length = -1;
            }

            length++;
            rows++;
            error += 6 * a + slopeX * 4;
            slopeX += a;
        } while (slopeY > slopeX);
    }

    error = SteepError(rows, halfHeight, a, b);
    slopeY = halfHeight * (4 * b);
    slopeX = rows * (4 * a);
    halfHeight += odd;

    for (;;) {
        top->m_x = x - rows;
        bottom->m_x = x - rows;
        top->m_length = length;
        bottom->m_length = length;
        top[height].m_length = length;
        bottom[height].m_length = length;
        length = 0;
        top->m_next = &top[height];
        top[height].m_next = top + 1;
        top++;
        bottom->m_next = &bottom[height];
        bottom[height].m_next = bottom + 1;
        bottom--;

        if (--halfHeight <= 0) {
            break;
        }

        if (error <= 0) {
            rows++;
            slopeX += 4 * a;
            error += slopeX;
        }

        top[height].m_x = x + rows - 1 + odd;
        bottom[height].m_x = x + rows - 1 + odd;
        top[height].m_flags = 0;
        bottom[height].m_flags = 0;
        top->m_flags = 0x20;
        bottom->m_flags = 0x20;
        error += 6 * b - slopeY;
        slopeY -= 4 * b;
    }

    last->m_next = 0;
}

// cuts a span down to the columns p_left to p_right: m_unk0x04 takes the first and the last pixel that
// remain, flags 8 and 0x10 mark the cut sides, 4 an empty span
static __forceinline void ClipSpan(Span* p_span, int p_left, int p_right)
{
    int overlap = p_right - p_span->m_x - p_span->m_length;

    if (overlap < 0) {
        p_span->m_length += overlap;

        if (p_span->m_length < 0) {
            p_span->m_flags |= 4;
        }
        else {
            p_span->m_unk0x04[1] = p_right;
            p_span->m_unk0x04[0] = p_span->m_x;
            p_span->m_flags |= 0x10;
        }
    }

    overlap = p_span->m_x - p_left;

    if (overlap < 0) {
        p_span->m_length += overlap;

        if (p_span->m_length < 0) {
            p_span->m_flags |= 4;
        }
        else {
            p_span->m_unk0x04[0] = p_left;
            p_span->m_unk0x04[1] = p_left + p_span->m_length;
            p_span->m_flags |= 8;
        }
    }
}

// clips the rows of a span list, one for each line of p_bounds, to the ellipse
// FUNCTION: RCRACERS 0x00447fb5
void __cdecl ClipSpansToEllipse(Span* p_spans, const Rect* p_bounds)
{
    int width = p_bounds->right - p_bounds->x + 1;
    int x = ((unsigned int) width >> 1) + p_bounds->x + (width & 1);
    int height = p_bounds->bottom - p_bounds->y + 1;
    int halfHeight = (unsigned int) height >> 1;
    int b = SquaredHalfWidth(width, height, halfHeight);
    int a = halfHeight * halfHeight;
    int error = (1 - b) * (2 * a) + b + (halfHeight - 1) * halfHeight * (2 * b);

    Span* top = p_spans;
    Span* bottom = p_spans + (height - 1);
    int slopeY = halfHeight * b;
    int slopeX = 0;
    int length = (height & 1) - 1;
    int rows = 0;

    if (slopeY > slopeX) {
        do {
            if (error >= 0) {
                ClipSpan(top, x, x + length);
                ClipSpan(bottom, x, x + length);
                top++;
                bottom--;
                halfHeight--;
                slopeY -= b;
                error -= slopeY * 4;
            }

            x--;
            length += 2;
            rows++;
            error += 6 * a + slopeX * 4;
            slopeX += a;
        } while (slopeY > slopeX);
    }

    error = SteepError(rows, halfHeight, a, b);
    slopeY = halfHeight * (4 * b);
    slopeX = rows * (4 * a);

    do {
        ClipSpan(top, x, x + length);
        ClipSpan(bottom, x, x + length);
        top++;
        bottom--;

        if (error <= 0) {
            rows++;
            length += 2;
            x--;
            slopeX += 4 * a;
            error += slopeX;
        }

        error += 6 * b - slopeY;
        slopeY -= 4 * b;
    } while (--halfHeight >= 0);
}
