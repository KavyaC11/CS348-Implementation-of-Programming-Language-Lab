static int global_count = 0;
unsigned long values[3] = { [0] = 1, [1] = 2, [2] = 3, };
char message[4] = "abc";

int add(int a, int b)
{
    int sum = a + b;
    return sum;
}

int variadic(int first, ...)
{
    return first;
}

int old_style(a, b)
{
    int a;
    int b;
    return a + b;
}

int main()
{
    int i = 0, x = 1, y = 2;
    int arr[5] = {1, 2, 3, 4, 5};
    Bool flag = 1;

start:
    x = add(x, y);
    arr[2]++;
    ++i;
    y--;
    --x;

    x *= 2;
    x /= 2;
    x %= 5;
    x += y;
    x -= 1;
    x <<= 1;
    x >>= 1;
    x &= y;
    x ^= y;
    x |= y;

    if ((x < y) || (x >= y && flag))
        x = (x == y) ? x + 1 : x - 1;
    else
        x = ~x;

    while (i < 3) {
        i = i + 1;
        if (i != 2) continue;
        break;
    }

    do {
        y = y - 1;
    } while (y > 0);

    for (i = 0; i < 3; i = i + 1) {
        arr[i] = arr[i] << 1;
    }

    for (int j = 0; j < 2; j = j + 1) {
        x = x + j;
    }

    case 1:
        x = x | y;
    default:
        x = x & y;

    return x, y;
}
