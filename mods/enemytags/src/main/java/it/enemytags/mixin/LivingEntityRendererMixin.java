package it.enemytags.mixin;

import it.enemytags.EnemyTag;
import net.minecraft.client.renderer.entity.LivingEntityRenderer;
import net.minecraft.world.entity.LivingEntity;
import org.spongepowered.asm.mixin.Mixin;
import org.spongepowered.asm.mixin.injection.At;
import org.spongepowered.asm.mixin.injection.Inject;
import org.spongepowered.asm.mixin.injection.callback.CallbackInfoReturnable;

/** Forza la visibilita' del nametag sui nemici (di base molti mob non lo mostrano). */
@Mixin(LivingEntityRenderer.class)
public abstract class LivingEntityRendererMixin {

    @Inject(method = "shouldShowName", at = @At("HEAD"), cancellable = true)
    private void enemytags$show(LivingEntity entity, double distanceSq, CallbackInfoReturnable<Boolean> cir) {
        if (EnemyTag.applies(entity, distanceSq)) {
            cir.setReturnValue(true);
        }
    }
}
