#include <unity.h>
#include "launcher.h"

static uint8_t bytes[800*480*2];
static Framebuffer display(800,480,bytes);
static Contacts touch;
static raith::Game game(display,touch);

void setUp() { touch.reset(); }
void tearDown() {}
static uint32_t checksum() {
    uint32_t h=2166136261u;
    for(auto byte:bytes) h=(h^byte)*16777619u;
    return h;
}
static void navigation() {
    arcade::Launcher launcher;
    launcher.frame(game);
    TEST_ASSERT_FALSE(launcher.in_game());
    const auto menu=checksum();
    TEST_ASSERT_NOT_EQUAL(0,display.get_pixel(24,116));
    TEST_ASSERT_NOT_EQUAL(0,display.get_pixel(24,280));

    launcher.frame(game);
    TEST_ASSERT_EQUAL_UINT32(menu,checksum());

    touch.update(0,96,190,true);
    launcher.frame(game);
    TEST_ASSERT_TRUE(launcher.in_game());
    TEST_ASSERT_NOT_EQUAL(menu,checksum());
    const auto hello=checksum();
    unsigned white=0;
    for(int y=180;y<280;++y)
        for(int x=90;x<700;++x)
            if(display.get_pixel(x,y)==0xffff) ++white;
    TEST_ASSERT_TRUE(white>100);
    TEST_ASSERT_NOT_EQUAL(0,display.get_pixel(24,400));

    // Moving the original held contact to Back must not navigate.
    touch.update(0,100,420,true);
    launcher.frame(game);
    TEST_ASSERT_TRUE(launcher.in_game());
    TEST_ASSERT_EQUAL_UINT32(hello,checksum());
    touch.update(0,100,420,false);
    launcher.frame(game);
    touch.update(0,100,420,true);
    launcher.frame(game);
    TEST_ASSERT_FALSE(launcher.in_game());
    TEST_ASSERT_EQUAL_UINT32(menu,checksum());

    // Holding Back and moving onto a game does not reopen it.
    touch.update(0,96,190,true);
    launcher.frame(game);
    TEST_ASSERT_FALSE(launcher.in_game());
    touch.update(0,96,190,false);
    launcher.frame(game);
    touch.update(0,96,190,true);
    launcher.frame(game);
    TEST_ASSERT_TRUE(launcher.in_game());
    TEST_ASSERT_EQUAL_UINT32(hello,checksum());
}
int main() {
    UNITY_BEGIN();
    RUN_TEST(navigation);
    return UNITY_END();
}
