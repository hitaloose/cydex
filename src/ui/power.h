#pragma once

#include <cstdint>

// Brilho e "apagar tela" (Ajustes 05). Telas pedem o brilho por aqui, não
// direto no backlight, pra que acordar volte ao nível certo.
void power_init();
// Chamar no loop: apaga a tela depois do tempo sem toque (nunca na Vitrine).
void power_tick();
// Nível fixo (%), fora do dia/noite: só a prévia dos sliders de Ajustes.
void power_set_level(uint8_t percent);
// Brilho dos Ajustes (o de dia ou o de noite, conforme o sol). Vale pra todas
// as telas, Vitrine também.
void power_use_normal_level();
// Já passou do pôr do sol? false sem localidade ou sem hora (NTP).
bool power_is_night();
// A localidade mudou (PUT/DELETE /location): reavalia dia/noite na hora.
void power_location_changed();
// Os brilhos dos Ajustes mudaram (PUT /settings): reaplica o da hora.
void power_settings_changed();
// Aperto do botão físico, com as regras do toque. true = a tela estava apagada
// e só acendeu (este aperto não faz mais nada).
bool power_button_press();
// Quem decide se um toque em (x, y) fica sem o clique (a Vitrine: o toque no
// sprite toca o cry no lugar). nullptr = sempre clica.
typedef bool (*PowerClickMute)(int16_t x, int16_t y);
void power_set_click_mute(PowerClickMute f);
// Acende a tela (se apagada) e zera o tempo sem toque. Avisos do Claude Code.
void power_wake();
// O computador dormiu (POST /sleep): apaga a tela, até na Vitrine, mas não
// enquanto houver aviso aberto. Aviso novo acende só o CYD e, quando o último
// fecha, apaga de novo. Toque (usar o CYD) ou POST /wake saem desse modo.
void power_remote_sleep();
void power_remote_wake();
// POST /wake?ttl=<s> (api 5): rede de segurança. Sem prazo valendo, é um
// /wake e começa o prazo; com prazo valendo, só estende (não acende nem conta
// como toque). Se ninguém renovar a tempo, power_tick() chama o
// power_remote_sleep(). Toque, /sleep e /wake sem ttl cancelam o prazo.
// Devolve true se foi um /wake de verdade.
bool power_remote_keepalive(uint32_t ttl_s);
