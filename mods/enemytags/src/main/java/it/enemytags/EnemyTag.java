package it.enemytags;

import java.util.LinkedHashMap;
import java.util.Map;

import net.minecraft.ChatFormatting;
import net.minecraft.client.Minecraft;
import net.minecraft.core.registries.BuiltInRegistries;
import net.minecraft.network.chat.Component;
import net.minecraft.network.chat.MutableComponent;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.EquipmentSlot;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.entity.monster.Enemy;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.item.ItemStack;

/** Logica condivisa: chi mostra il tag e come e' fatto il testo. */
public final class EnemyTag {

    /** Distanza massima (in blocchi) entro cui mostrare il tag. */
    public static final double MAX_DISTANCE = 48.0;

    private static final EquipmentSlot[] ARMOR_SLOTS = {
            EquipmentSlot.HEAD, EquipmentSlot.CHEST, EquipmentSlot.LEGS, EquipmentSlot.FEET
    };

    private EnemyTag() {}

    /** Nemici = mostri ostili (Enemy) e altri giocatori. */
    public static boolean applies(Entity entity, double distanceSq) {
        if (!(entity instanceof LivingEntity living)) return false;
        if (!living.isAlive()) return false;
        if (distanceSq > MAX_DISTANCE * MAX_DISTANCE) return false;
        Minecraft mc = Minecraft.getInstance();
        if (living == mc.player || living == mc.getCameraEntity()) return false;
        return living instanceof Enemy || living instanceof Player;
    }

    public static Component build(Entity entity) {
        LivingEntity living = (LivingEntity) entity;

        MutableComponent line = Component.empty().append(living.getDisplayName().copy());

        float hp = living.getHealth();
        float max = living.getMaxHealth();
        ChatFormatting hpColor = hp / max > 0.66f ? ChatFormatting.GREEN
                : hp / max > 0.33f ? ChatFormatting.YELLOW : ChatFormatting.RED;
        line.append(Component.literal("  ♥ " + fmt(hp) + "/" + fmt(max)).withStyle(hpColor));

        int armor = living.getArmorValue();
        if (armor > 0) {
            line.append(Component.literal("  ⛨ " + armor).withStyle(ChatFormatting.AQUA));
        }

        // Materiali dell'armatura indossata, es. "diamante x3, ferro x1"
        Map<String, Integer> materials = new LinkedHashMap<>();
        Map<String, ChatFormatting> colors = new LinkedHashMap<>();
        for (EquipmentSlot slot : ARMOR_SLOTS) {
            ItemStack stack = living.getItemBySlot(slot);
            if (stack.isEmpty()) continue;
            String path = BuiltInRegistries.ITEM.getKey(stack.getItem()).getPath();
            int idx = path.lastIndexOf('_');
            String mat = idx > 0 ? path.substring(0, idx) : path;
            materials.merge(mat, 1, Integer::sum);
            colors.putIfAbsent(mat, color(mat));
        }
        if (!materials.isEmpty()) {
            line.append(Component.literal("  [").withStyle(ChatFormatting.GRAY));
            boolean first = true;
            for (Map.Entry<String, Integer> e : materials.entrySet()) {
                if (!first) line.append(Component.literal(", ").withStyle(ChatFormatting.GRAY));
                first = false;
                line.append(Component.literal(name(e.getKey()) + " x" + e.getValue())
                        .withStyle(colors.get(e.getKey())));
            }
            line.append(Component.literal("]").withStyle(ChatFormatting.GRAY));
        }
        return line;
    }

    private static String fmt(float v) {
        return v == (int) v ? Integer.toString((int) v) : String.format("%.1f", v);
    }

    private static String name(String material) {
        return switch (material) {
            case "leather" -> "cuoio";
            case "chainmail" -> "maglia";
            case "iron" -> "ferro";
            case "golden" -> "oro";
            case "diamond" -> "diamante";
            case "netherite" -> "netherite";
            case "turtle" -> "tartaruga";
            default -> material;
        };
    }

    private static ChatFormatting color(String material) {
        return switch (material) {
            case "leather" -> ChatFormatting.GOLD;
            case "chainmail" -> ChatFormatting.GRAY;
            case "iron" -> ChatFormatting.WHITE;
            case "golden" -> ChatFormatting.YELLOW;
            case "diamond" -> ChatFormatting.AQUA;
            case "netherite" -> ChatFormatting.DARK_GRAY;
            case "turtle" -> ChatFormatting.GREEN;
            default -> ChatFormatting.WHITE;
        };
    }
}
