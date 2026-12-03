#include "search.h"

/* TODO 1: Polynomial hash-ийг Horner-ийн аргаар O(length) хугацаанд бод.
 * Дараагийн байтыг нэмэх бүрдээ RK_MOD модуль авна.
 */
uint64_t rk_hash(const unsigned char *data, size_t length)
{
        uint64_t hash = 0;

    for (size_t i = 0; i < length; i++)
    {
        hash = (hash * RK_BASE + data[i]) % RK_MOD;
    }

    return hash;
}

/* TODO 2: Цонхны hash-ийг O(1) хугацаанд шинэчил.
 * Хуучин эхний байтын high_power-тэй гишүүнийг хасаад, нэг зэргээр
 * шилжүүлэн шинэ байтыг нэмнэ. Модультай хасалт сөрөг болж болохыг
 * анхаар; unsigned хальж буурсан утга нь зөв модуль гэсэн үг биш.
 */
uint64_t rk_roll(uint64_t current, unsigned char outgoing,
                 unsigned char incoming, uint64_t high_power)
{
    uint64_t removed;

    removed = (outgoing * high_power) % RK_MOD;

    current = (current + RK_MOD - removed) % RK_MOD;

    current = (current * RK_BASE + incoming) % RK_MOD;

    return current;
}

/* TODO 3: Rolling hash-аар бүх олдцыг хай.
 *
 * - search.h дахь оролт болон буцаах утгын гэрээг мөрдөнө.
 * - Pattern ба эхний цонхны hash, high_power-ийг нэг удаа тооцно.
 * - Hash таарсан бүрт байт бүрээр баталгаажуулна (memcmp зөвшөөрнө).
 *   Hash тэнцүү байлаа ч өөр текст байж болно.
 * - Жинхэнэ match бүрт emit(start, context) дуудна.
 * - Цонхыг нэг байтаар шилжүүлж, давхцсан match-үүдийг ч олно.
 *
 * Hash тооцоолол ба шилжилт O(n+m). Байт бүрээр баталгаажуулах
 * нэмэлт хугацаа O(H*m), H = hash тэнцсэн цонхны тоо.
 * Нийт хамгийн муу хугацаа O(n*m); тогтмол модуль хэрэглэж байгаа
 * учраас дурын оролтод шугаман хугацаа гэж батлахгүй.
 * Нэмэлт санах ой O(1). Emit-ийн өөрийн ажлыг хугацаанд оруулаагүй.
 * main() аль хэдийн -i сонголтын нормчлолыг хийсэн байна.
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL ||
        (n > 0 && text == NULL))
    {
        return SEARCH_BAD_ARGUMENT;
    }

    if (n == 0 || m > n)
    {
        return SEARCH_OK;
            }

    uint64_t pattern_hash = rk_hash(pattern, m);
    uint64_t text_hash = rk_hash(text, m);

    uint64_t high_power = 1;

    for (size_t i = 1; i < m; i++)
    {
        high_power = (high_power * RK_BASE) % RK_MOD;
    }

    size_t last = n - m;

    for (size_t i = 0; ; i++)
    {
        if (pattern_hash == text_hash)
        {
            if (memcmp(text + i, pattern, m) == 0)
            {
                if (emit(i, context) != 0)
                {
                    return SEARCH_OUTPUT_ERROR;
                }
            }
        }

        if (i == last)
        {
            break;
        }

        text_hash = rk_roll(text_hash,
                            text[i],
                            text[i + m],
                            high_power);
    }

    return SEARCH_OK;
}
