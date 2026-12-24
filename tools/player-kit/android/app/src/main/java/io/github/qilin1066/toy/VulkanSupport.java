package io.github.qilin1066.toy;

// What the launcher says about the device's Vulkan version (tested on a desktop JVM: DiscSheetsTest).
//
// Android answers with the version the device's maker declared for it (0: none), not by asking the
// driver: a device whose driver was replaced can have a newer one. So a device below 1.3 is told
// what is missing and may still build; the game itself asks the driver when it starts.
final class VulkanSupport {
    private static final int NEEDED = 0x00403000;  // 1.3.0, as VK_MAKE_API_VERSION packs it

    private VulkanSupport() {}

    static boolean enough(int version) { return version >= NEEDED; }

    // "Vulkan 1.1", or "no Vulkan" for a device that declares none.
    static String name(int version) {
        return version <= 0 ? "no Vulkan" : "Vulkan " + (version >> 22 & 0x7F) + "." + (version >> 12 & 0x3FF);
    }

    static String status(int version) {
        return "This device has " + name(version) + ". The game needs Vulkan 1.3.";
    }

    static String beforeBuilding(int version) {
        return "Android reports " + name(version) + " for this device. The game is drawn with Vulkan 1.3, which is part of "
            + "the graphics driver: only a system update from the device's maker can add it, not this app.\n\n"
            + "The build itself would work, but takes a while, and the game would then stop as it starts, saying what the "
            + "driver lacks. Build only if you know this device's driver is newer than Android reports.";
    }
}
