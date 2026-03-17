#include "gtest/gtest.h"
extern "C" {
#include "ring_buf.h"
}

TEST(ring_buf, basic_test) {
  ringbuf_t rb = ringbuf_alloc(2, sizeof(int));

  int a = 1;
  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  EXPECT_FALSE(ringbuf_put(&rb, &a, sizeof(a)));

  int b;
  EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
  EXPECT_EQ(a, b);
  EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
  EXPECT_EQ(a, b);
  EXPECT_FALSE(ringbuf_get(&rb, &b, sizeof(b)));

  ringbuf_free(&rb);
}

TEST(ring_buf, cont_write) {
  ringbuf_t rb = ringbuf_alloc(10, sizeof(int));

  int a = 1;
  for (int i = 0; i < 1111; ++i) {
    EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
    a++;
    EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
    a++;
    EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
    a++;

    int b;
    EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
    EXPECT_EQ(b, a - 3);
    EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
    EXPECT_EQ(b, a - 2);
    EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
    EXPECT_EQ(b, a - 1);
  }

  ringbuf_free(&rb);
}

bool count(const void *data, void *user)
{
  EXPECT_TRUE(data != NULL);
  int *c = (int *)user;
  (*c)++;
  return true; /* count all */
}
bool drop(const void *data, void *user)
{
  const int *e = (const int *)data;
  int *c = (int *)user;
  EXPECT_EQ(*e, *c);
  (*c)++;
  return true; /* drop all */
}

TEST(ring_buf, iterator) {
  ringbuf_t rb = ringbuf_alloc(10, sizeof(int));
  int n = 8;
  for (int i = 0; i < n; ++i)
    EXPECT_TRUE(ringbuf_put(&rb, &i, sizeof(i)));

  int c = 0;
  ringbuf_iter_while(&rb, count, &c);
  EXPECT_EQ(c, n);

  c = 0;
  ringbuf_drop_while(&rb, drop, &c);

  int b;
  EXPECT_FALSE(ringbuf_get(&rb, &b, sizeof(b))); /* empty! */

  ringbuf_free(&rb);
}


TEST(ring_buf, full) {
  int n = 3;
  ringbuf_t rb = ringbuf_alloc(n, sizeof(int));
  int a = 1;
  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  a++;
  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  a++;
  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  a++;
  EXPECT_FALSE(ringbuf_put(&rb, &a, sizeof(a))); /* full! */

  int b;
  EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
  EXPECT_EQ(b, a - n);

  EXPECT_TRUE(ringbuf_put(&rb, &a, sizeof(a)));
  a++;
  EXPECT_FALSE(ringbuf_put(&rb, &a, sizeof(a))); /* full! */

  EXPECT_TRUE(ringbuf_get(&rb, &b, sizeof(b)));
  EXPECT_EQ(b, a - n);

  ringbuf_free(&rb);
}

int main(int argc, char** argv)
{
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
