package it.sculknet;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

import net.minecraft.client.multiplayer.ClientLevel;
import net.minecraft.core.BlockPos;
import net.minecraft.tags.BlockTags;
import net.minecraft.world.level.block.entity.BlockEntity;
import net.minecraft.world.level.block.entity.CalibratedSculkSensorBlockEntity;
import net.minecraft.world.level.block.entity.SculkSensorBlockEntity;
import net.minecraft.world.level.block.entity.SculkShriekerBlockEntity;
import net.minecraft.world.level.chunk.LevelChunk;

/**
 * Trova sculk sensor e shrieker vicini al giocatore e calcola quali sensori
 * sono "collegati" a uno shrieker, cioe' quali possono far arrivare una
 * vibrazione fino a un generatore di warden (anche passando da altri sensori).
 */
public final class SculkScanner {

    public enum Kind { SENSOR, CALIBRATED, SHRIEKER }

    /** listenRange = distanza massima da cui questo blocco "sente" una vibrazione. */
    public record Node(BlockPos pos, Kind kind, double listenRange) {
        public boolean isSensor() { return kind != Kind.SHRIEKER; }
    }

    public record Result(List<Node> nodes, Set<BlockPos> connected) {
        public static final Result EMPTY = new Result(List.of(), Set.of());
    }

    // Valori vanilla: sensor 8 blocchi, calibrated 16, shrieker 8.
    private static final double SENSOR_RANGE = 8.0;
    private static final double CALIBRATED_RANGE = 16.0;
    private static final double SHRIEKER_RANGE = 8.0;

    private SculkScanner() {}

    public static Result scan(ClientLevel level, BlockPos center, int chunkRadius) {
        List<Node> nodes = new ArrayList<>();
        int cx = center.getX() >> 4;
        int cz = center.getZ() >> 4;

        for (int dx = -chunkRadius; dx <= chunkRadius; dx++) {
            for (int dz = -chunkRadius; dz <= chunkRadius; dz++) {
                LevelChunk chunk = level.getChunk(cx + dx, cz + dz);
                for (BlockEntity be : chunk.getBlockEntities().values()) {
                    if (be instanceof CalibratedSculkSensorBlockEntity) {
                        nodes.add(new Node(be.getBlockPos(), Kind.CALIBRATED, CALIBRATED_RANGE));
                    } else if (be instanceof SculkSensorBlockEntity) {
                        nodes.add(new Node(be.getBlockPos(), Kind.SENSOR, SENSOR_RANGE));
                    } else if (be instanceof SculkShriekerBlockEntity) {
                        nodes.add(new Node(be.getBlockPos(), Kind.SHRIEKER, SHRIEKER_RANGE));
                    }
                }
            }
        }

        return new Result(nodes, computeConnected(level, nodes));
    }

    /**
     * Un sensore e' "connesso" se esiste un percorso sensore -> ... -> shrieker,
     * dove ogni passo e' una vibrazione che il blocco successivo riesce a sentire.
     * Si parte dagli shrieker e si risale all'indietro (BFS inversa).
     */
    private static Set<BlockPos> computeConnected(ClientLevel level, List<Node> nodes) {
        Set<BlockPos> connected = new HashSet<>();
        ArrayDeque<Node> queue = new ArrayDeque<>();

        for (Node n : nodes) {
            if (n.kind() == Kind.SHRIEKER) {
                connected.add(n.pos());
                queue.add(n);
            }
        }

        while (!queue.isEmpty()) {
            Node target = queue.poll();
            for (Node source : nodes) {
                if (!source.isSensor() || connected.contains(source.pos())) continue;
                if (canHear(level, source, target)) {
                    connected.add(source.pos());
                    queue.add(source);
                }
            }
        }
        return connected;
    }

    /** Il sensore "source" emette una vibrazione: "target" la sente? */
    private static boolean canHear(ClientLevel level, Node source, Node target) {
        double dist = Math.sqrt(source.pos().distSqr(target.pos()));
        if (dist > target.listenRange()) return false;
        return !isOccluded(level, source.pos(), target.pos());
    }

    /** Approssimazione: la lana (e simili) tra i due blocchi blocca le vibrazioni. */
    private static boolean isOccluded(ClientLevel level, BlockPos a, BlockPos b) {
        double ax = a.getX() + 0.5, ay = a.getY() + 0.5, az = a.getZ() + 0.5;
        double dx = b.getX() + 0.5 - ax, dy = b.getY() + 0.5 - ay, dz = b.getZ() + 0.5 - az;
        double len = Math.sqrt(dx * dx + dy * dy + dz * dz);
        int steps = (int) Math.ceil(len * 2);
        BlockPos.MutableBlockPos p = new BlockPos.MutableBlockPos();
        for (int i = 1; i < steps; i++) {
            double t = (double) i / steps;
            p.set(ax + dx * t, ay + dy * t, az + dz * t);
            if (p.equals(a) || p.equals(b)) continue;
            if (level.getBlockState(p).is(BlockTags.OCCLUDES_VIBRATION_SIGNALS)) return true;
        }
        return false;
    }
}
