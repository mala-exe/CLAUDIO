package it.enemytags.mixin;

import it.enemytags.EnemyTag;
import net.minecraft.client.renderer.entity.EntityRenderer;
import net.minecraft.network.chat.Component;
import net.minecraft.world.entity.Entity;
import org.spongepowered.asm.mixin.Mixin;
import org.spongepowered.asm.mixin.injection.At;
import org.spongepowered.asm.mixin.injection.Inject;
import org.spongepowered.asm.mixin.injection.callback.CallbackInfoReturnable;

/** Sostituisce il testo del nametag con nome + vita + armatura. */
@Mixin(EntityRenderer.class)
public abstract class EntityRendererMixin {

    @Inject(method = "getNameTag", at = @At("HEAD"), cancellable = true)
    private void enemytags$text(Entity entity, CallbackInfoReturnable<Component> cir) {
        if (EnemyTag.applies(entity, 0)) {
            cir.setReturnValue(EnemyTag.build(entity));
        }
    }
}
