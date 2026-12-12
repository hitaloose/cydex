//! Quando o status passa a dizer "offline" e quando ler de novo. A falha
//! isolada (CYD ocupado com outro cliente, um RST) quem absorve é o
//! `fetch_status`, que repete o `GET /` depois de 1 s: se as duas falharem,
//! é offline na hora. Esperar outro ciclo deixava o card em "Conectado" por
//! 30 s com o CYD desligado.
//! Offline, lê a cada 5 s por uns 2 min (a placa religando volta rápido) e
//! depois a cada 30 s. Fora do ciclo, uma requisição que não conectou
//! acorda o status (`Api::lost`).

use std::time::Duration;

/// O que mudou com a leitura de status que acabou de terminar.
#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum Step {
    /// Respondeu. `back` = estava mostrando offline.
    Online { back: bool },
    /// Não respondeu. `changed` = antes mostrava online.
    Offline { changed: bool },
}

/// Leitura normal.
pub const POLL: Duration = Duration::from_secs(30);
/// Offline: tenta de novo a cada…
pub const POLL_OFFLINE: Duration = Duration::from_secs(5);
/// …até tantas falhas seguidas (~2 min); depois volta ao `POLL`.
pub const FAST_FAILS: u32 = 20;

#[derive(Default, Debug)]
pub struct OnlineTracker {
    fails: u32,
    /// O que a tela mostra agora.
    shown_online: bool,
}

impl OnlineTracker {
    pub fn step(&mut self, ok: bool) -> Step {
        let was = self.shown_online;
        self.shown_online = ok;
        if ok {
            self.fails = 0;
            Step::Online { back: !was }
        } else {
            self.fails += 1;
            Step::Offline { changed: was }
        }
    }

    /// A tela mostra "Conectado" agora.
    pub fn shown_online(&self) -> bool {
        self.shown_online
    }

    /// Espera até a próxima leitura.
    pub fn next_poll(&self) -> Duration {
        match self.fails {
            0 => POLL,
            n if n < FAST_FAILS => POLL_OFFLINE,
            _ => POLL,
        }
    }

    /// Endereço ou chave mudaram: o último status não vale mais.
    pub fn reset(&mut self) {
        *self = Self::default();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn steps_report_changes() {
        let mut t = OnlineTracker::default();
        assert_eq!(t.step(false), Step::Offline { changed: false });
        assert_eq!(t.step(true), Step::Online { back: true });
        assert_eq!(t.step(true), Step::Online { back: false });
        assert!(t.shown_online());
        assert_eq!(t.step(false), Step::Offline { changed: true });
        assert_eq!(t.step(false), Step::Offline { changed: false });
        assert!(!t.shown_online());
    }

    #[test]
    fn polls_fast_while_recently_offline() {
        let mut t = OnlineTracker::default();
        assert_eq!(t.next_poll(), POLL);
        t.step(true);
        assert_eq!(t.next_poll(), POLL);
        t.step(false);
        assert_eq!(t.next_poll(), POLL_OFFLINE);
        for _ in 1..FAST_FAILS {
            t.step(false);
        }
        assert_eq!(t.next_poll(), POLL);
        t.step(true);
        assert_eq!(t.next_poll(), POLL);
    }

    #[test]
    fn reset_forgets_shown_state() {
        let mut t = OnlineTracker::default();
        t.step(true);
        t.reset();
        assert!(!t.shown_online());
    }
}
