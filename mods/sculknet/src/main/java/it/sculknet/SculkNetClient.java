package it.sculknet;

import java.util.Comparator;
import java.util.List;

import com.mojang.blaze3d.platform.InputConstants;
import net.fabricmc.api.ClientModInitializer;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.fabricmc.fabric.api.client.keymapping.v1.KeyMappingHelper;
import net.minecraft.client.KeyMapping;
import net.minecraft.client.Minecraft;
import net.minecraft.client.multiplayer.ClientLevel;
import net.minecraft.core.BlockPos;
import net.minecraft.core.particles.DustParticleOptions;
import net.minecraft.network.chat.Component;
import net.minecraft.resources.Identifier;
import net.minecraft.world.phys.Vec3;
import org.lwjgl.glfw.GLFW;

/**
 * Overlay client-side: particelle rosse sui sensori collegati a uno shrieker,
 * verdi su quelli non collegati, viola sugli shrieker. Con il secondo tasto
 * si vede anche l'anello del raggio di ascolto dei sensori piu' vicini.
 */
public class SculkNetClient implements ClientModInitializer {

    // Colori 0xRRGGBB
    private static final int RED = 0xFF2020;
    private static final int GREEN = 0x20FF40;
    private static final int PURPLE = 0xC040FF;
    private static final int CYAN = 0x40E0FF;

    private static final int SCAN_RADIUS_CHUNKS = 4;   // ~64 blocchi
    private static final int SCAN_EVERY_TICKS = 20;    // rianalizza ogni secondo
    private static final int DRAW_EVERY_TICKS = 5;
    private static final int MAX_RANGE_RINGS = 4;      // anelli contemporanei (nearest first)
    private static final int RING_POINTS = 48;

    private static KeyMapping toggleKey;
    private static KeyMapping rangeKey;

    private boolean overlayOn = false;
    private boolean rangesOn = false;
    private SculkScanner.Result result = SculkScanner.Result.EMPTY;
    private int tick = 0;

    @Override
    public void onInitializeClient() {
        KeyMapping.Category category =
                KeyMapping.Category.register(Identifier.fromNamespaceAndPath("sculknet", "main"));

        toggleKey = KeyMappingHelper.registerKeyMapping(
                new KeyMapping("key.sculknet.toggle", InputConstants.Type.KEYSYM, GLFW.GLFW_KEY_G, category));
        rangeKey = KeyMappingHelper.registerKeyMapping(
                new KeyMapping("key.sculknet.ranges", InputConstants.Type.KEYSYM, GLFW.GLFW_KEY_H, category));

        ClientTickEvents.END_CLIENT_TICK.register(this::onTick);
    }

    private void onTick(Minecraft mc) {
        while (toggleKey.consumeClick()) {
            overlayOn = !overlayOn;
            say(mc, overlayOn ? "Reti sculk: ON (rosso = collegato a uno shrieker, verde = isolato)"
                              : "Reti sculk: OFF");
        }
        while (rangeKey.consumeClick()) {
            rangesOn = !rangesOn;
            say(mc, rangesOn ? "Raggio di ascolto: ON" : "Raggio di ascolto: OFF");
        }

        if (!overlayOn || mc.level == null || mc.player == null) return;
        tick++;

        ClientLevel level = mc.level;
        BlockPos playerPos = mc.player.blockPosition();

        if (tick % SCAN_EVERY_TICKS == 1) {
            result = SculkScanner.scan(level, playerPos, SCAN_RADIUS_CHUNKS);
        }
        if (tick % DRAW_EVERY_TICKS != 0) return;

        for (SculkScanner.Node n : result.nodes()) {
            int color;
            if (n.kind() == SculkScanner.Kind.SHRIEKER) color = PURPLE;
            else color = result.connected().contains(n.pos()) ? RED : GREEN;
            marker(level, n.pos(), color);
        }

        if (rangesOn) drawRanges(level, mc.player.position());
    }

    private static void marker(ClientLevel level, BlockPos pos, int color) {
        DustParticleOptions dust = new DustParticleOptions(color, 1.2f);
        // Piccolo ciuffo di particelle sopra il blocco, ben visibile da lontano
        for (int i = 0; i < 3; i++) {
            level.addAlwaysVisibleParticle(dust,
                    pos.getX() + 0.2 + level.getRandom().nextDouble() * 0.6,
                    pos.getY() + 1.05 + level.getRandom().nextDouble() * 0.4,
                    pos.getZ() + 0.2 + level.getRandom().nextDouble() * 0.6,
                    0, 0, 0);
        }
    }

    /** Anello orizzontale del raggio di ascolto attorno ai sensori piu' vicini al giocatore. */
    private void drawRanges(ClientLevel level, Vec3 playerPos) {
        List<SculkScanner.Node> nearest = result.nodes().stream()
                .filter(SculkScanner.Node::isSensor)
                .sorted(Comparator.comparingDouble(n -> n.pos().distToCenterSqr(playerPos)))
                .limit(MAX_RANGE_RINGS)
                .toList();

        for (SculkScanner.Node n : nearest) {
            DustParticleOptions dust = new DustParticleOptions(CYAN, 0.8f);
            double r = n.listenRange();
            double cx = n.pos().getX() + 0.5, cy = n.pos().getY() + 0.5, cz = n.pos().getZ() + 0.5;
            for (int i = 0; i < RING_POINTS; i++) {
                double a = 2 * Math.PI * i / RING_POINTS;
                level.addAlwaysVisibleParticle(dust,
                        cx + Math.cos(a) * r, cy, cz + Math.sin(a) * r, 0, 0, 0);
            }
        }
    }

    private static void say(Minecraft mc, String msg) {
        if (mc.player != null) mc.player.displayClientMessage(Component.literal(msg), true);
    }
}
