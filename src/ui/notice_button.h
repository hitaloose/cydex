#pragma once

// Botão físico: aperto curto fecha o aviso de cima, segurar 1 s fecha todos
// (só fecha: nunca responde um pedido de permissão). Com a tela apagada, o
// aperto só acende. Chamar no loop.
void notice_button_tick();
