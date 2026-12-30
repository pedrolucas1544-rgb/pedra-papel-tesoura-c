const SVGS = {
    Neutro: `
        <svg viewBox="0 0 120 120" xmlns="http://www.w3.org/2000/svg" aria-hidden="true">
            <circle cx="60" cy="60" r="44" fill="none" stroke="#475569" stroke-width="4" stroke-dasharray="8 8"/>
            <text x="60" y="72" text-anchor="middle" fill="#64748b" font-size="42" font-weight="700" font-family="Segoe UI, sans-serif">?</text>
        </svg>`,
    Pedra: `
        <svg viewBox="0 0 120 120" xmlns="http://www.w3.org/2000/svg" aria-hidden="true">
            <ellipse cx="60" cy="99" rx="38" ry="7" fill="rgba(0,0,0,0.3)"/>
            <path d="M22,76 L16,48 L36,24 L70,18 L98,36 L104,68 L84,92 L36,92 Z" fill="#475569" stroke="#1e293b" stroke-width="3" stroke-linejoin="round"/>
            <polygon points="36,24 70,18 74,45 42,48" fill="#94a3b8"/>
            <polygon points="16,48 36,24 42,48 33,74 22,76" fill="#64748b"/>
            <polygon points="70,18 98,36 104,68 84,92 64,66 74,45" fill="#334155"/>
            <polygon points="33,74 64,66 84,92 36,92" fill="#3f4e63"/>
            <path d="M38,28 L66,23" stroke="#cbd5e1" stroke-width="3" stroke-linecap="round"/>
        </svg>`,
    Papel: `
        <svg viewBox="0 0 120 120" xmlns="http://www.w3.org/2000/svg" aria-hidden="true">
            <ellipse cx="60" cy="105" rx="34" ry="6" fill="rgba(0,0,0,0.3)"/>
            <path d="M28,14 L74,14 L94,34 L94,100 L28,100 Z" fill="#f8fafc" stroke="#cbd5e1" stroke-width="3" stroke-linejoin="round"/>
            <polygon points="74,14 74,34 94,34" fill="#cbd5e1"/>
            <rect x="38" y="26" width="24" height="6" rx="3" fill="#3b82f6"/>
            <rect x="38" y="44" width="44" height="5" rx="2.5" fill="#94a3b8"/>
            <rect x="38" y="57" width="44" height="5" rx="2.5" fill="#cbd5e1"/>
            <rect x="38" y="70" width="36" height="5" rx="2.5" fill="#cbd5e1"/>
            <rect x="38" y="83" width="28" height="5" rx="2.5" fill="#cbd5e1"/>
        </svg>`,
    Tesoura: `
        <svg viewBox="0 0 120 120" xmlns="http://www.w3.org/2000/svg" aria-hidden="true">
            <ellipse cx="60" cy="104" rx="34" ry="6" fill="rgba(0,0,0,0.3)"/>
            <path d="M46,64 L98,26 L92,38 L52,70 Z" fill="#cbd5e1" stroke="#64748b" stroke-width="2" stroke-linejoin="round"/>
            <path d="M46,56 L98,94 L92,82 L52,50 Z" fill="#94a3b8" stroke="#475569" stroke-width="2" stroke-linejoin="round"/>
            <circle cx="56" cy="60" r="4" fill="#f8fafc" stroke="#475569" stroke-width="2"/>
            <circle cx="30" cy="40" r="14" fill="none" stroke="#ef4444" stroke-width="7"/>
            <circle cx="30" cy="80" r="14" fill="none" stroke="#ef4444" stroke-width="7"/>
            <path d="M41,47 L53,55" stroke="#ef4444" stroke-width="6" stroke-linecap="round"/>
            <path d="M41,73 L53,65" stroke="#ef4444" stroke-width="6" stroke-linecap="round"/>
        </svg>`
};

const NOMES_JOGADA = { 1: "Pedra", 2: "Papel", 3: "Tesoura" };
const STORAGE_KEY = "ppt_estado_navegador_v1";

const botoesJogada = document.querySelectorAll(".btn-jogada");
const btnSair = document.getElementById("btn-sair");
const btnLimpar = document.getElementById("btn-limpar");
const iconeJogador = document.getElementById("icone-jogador");
const iconePc = document.getElementById("icone-pc");
const textoJogador = document.getElementById("texto-jogador");
const textoPc = document.getElementById("texto-pc");
const bannerResultado = document.getElementById("mensagem-resultado");
const subtitulo = document.querySelector(".subtitulo");

let modoServidor = false;

function definirSvg(elemento, nome) {
    elemento.innerHTML = SVGS[nome] || SVGS.Neutro;
}

btnLimpar.addEventListener("click", async () => {
    if (!confirm("Deseja zerar todo o placar e o histórico de partidas?")) {
        return;
    }

    definirBotoesHabilitados(false);
    btnLimpar.disabled = true;

    try {
        let estado;
        if (modoServidor) {
            const resp = await fetch("/api/limpar", { method: "POST" });
            estado = await resp.json();
        } else {
            localStorage.removeItem(STORAGE_KEY);
            estado = carregarEstadoLocal();
        }

        definirSvg(iconeJogador, "Neutro");
        definirSvg(iconePc, "Neutro");
        textoJogador.textContent = "Escolha abaixo";
        textoPc.textContent = "Aguardando";
        bannerResultado.className = "resultado-banner";
        bannerResultado.textContent = "Placar zerado! Faça sua jogada!";
        renderizarEstado(estado);
    } catch {
        bannerResultado.textContent = "Erro ao limpar histórico.";
    } finally {
        definirBotoesHabilitados(true);
        btnLimpar.disabled = false;
    }
});

function inicializarIcones() {
    definirSvg(iconeJogador, "Neutro");
    definirSvg(iconePc, "Neutro");
    document.querySelectorAll(".icone-btn").forEach((el) => {
        definirSvg(el, el.dataset.svg);
    });
}

function definirBotoesHabilitados(habilitado) {
    botoesJogada.forEach((btn) => {
        btn.disabled = !habilitado;
    });
}

function carregarEstadoLocal() {
    try {
        const salvo = localStorage.getItem(STORAGE_KEY);
        if (salvo) {
            return JSON.parse(salvo);
        }
    } catch {
        /* Ignora erro de storage */
    }
    return {
        placar: { total: 0, vitorias: 0, derrotas: 0, empates: 0 },
        historico: []
    };
}

function salvarEstadoLocal(estado) {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(estado));
}

function jogarModoNavegador(codigoJogada) {
    const jogadaNum = Number(codigoJogada);
    const pcNum = Math.floor(Math.random() * 3) + 1;

    const escolhaJogador = NOMES_JOGADA[jogadaNum];
    const escolhaPc = NOMES_JOGADA[pcNum];

    let resultado = "Empate";
    if (
        (jogadaNum === 1 && pcNum === 3) ||
        (jogadaNum === 2 && pcNum === 1) ||
        (jogadaNum === 3 && pcNum === 2)
    ) {
        resultado = "Vitoria";
    } else if (jogadaNum !== pcNum) {
        resultado = "Derrota";
    }

    const estado = carregarEstadoLocal();
    estado.placar.total += 1;
    if (resultado === "Vitoria") estado.placar.vitorias += 1;
    else if (resultado === "Derrota") estado.placar.derrotas += 1;
    else estado.placar.empates += 1;

    estado.historico.unshift({
        escolhaJogador,
        escolhaPc,
        resultado,
        dataHora: new Date().toLocaleString("pt-BR")
    });
    estado.historico = estado.historico.slice(0, 20);

    salvarEstadoLocal(estado);
    return { rodada: { escolhaJogador, escolhaPc, resultado }, estado };
}

function criarCelulaJogada(nomeJogada) {
    const td = document.createElement("td");
    const wrapper = document.createElement("span");
    wrapper.className = "celula-jogada";

    const mini = document.createElement("span");
    mini.className = "mini-icone";
    definirSvg(mini, nomeJogada);

    const texto = document.createElement("span");
    texto.textContent = nomeJogada;

    wrapper.append(mini, texto);
    td.appendChild(wrapper);
    return td;
}

function renderizarEstado(estado) {
    const { placar, historico } = estado;
    const taxa = placar.total > 0
        ? ((placar.vitorias * 100) / placar.total).toFixed(1)
        : "0.0";

    document.getElementById("total").textContent = placar.total;
    document.getElementById("vitorias").textContent = placar.vitorias;
    document.getElementById("derrotas").textContent = placar.derrotas;
    document.getElementById("empates").textContent = placar.empates;
    document.getElementById("aproveitamento").textContent = `${taxa}%`;

    const tbody = document.getElementById("historico");
    tbody.replaceChildren();

    if (!historico || historico.length === 0) {
        const tr = document.createElement("tr");
        const td = document.createElement("td");
        td.colSpan = 4;
        td.className = "vazio";
        td.textContent = "Nenhuma partida registrada ainda.";
        tr.appendChild(td);
        tbody.appendChild(tr);
        return;
    }

    historico.forEach((partida) => {
        const tr = document.createElement("tr");

        const tdJog = criarCelulaJogada(partida.escolhaJogador);
        const tdPc = criarCelulaJogada(partida.escolhaPc);

        const tdRes = document.createElement("td");
        const badge = document.createElement("span");
        badge.className = `badge ${partida.resultado.toLowerCase()}`;
        badge.textContent = partida.resultado === "Vitoria" ? "Vitória" : partida.resultado;
        tdRes.appendChild(badge);

        const tdData = document.createElement("td");
        tdData.textContent = partida.dataHora;

        tr.append(tdJog, tdPc, tdRes, tdData);
        tbody.appendChild(tr);
    });
}

async function carregarPlacarInicial() {
    if (window.location.protocol.startsWith("http")) {
        try {
            const resp = await fetch("/api/placar");
            if (resp.ok) {
                const estado = await resp.json();
                modoServidor = true;
                subtitulo.textContent = "Conectado ao backend em C + SQLite";
                renderizarEstado(estado);
                return;
            }
        } catch {
            /* Cai para o modo navegador */
        }
    }

    modoServidor = false;
    subtitulo.textContent = "Modo Navegador (placar salvo localmente no browser)";
    renderizarEstado(carregarEstadoLocal());
}

async function jogar(codigoJogada) {
    definirBotoesHabilitados(false);

    definirSvg(iconeJogador, "Pedra");
    definirSvg(iconePc, "Pedra");
    textoJogador.textContent = "Jogando...";
    textoPc.textContent = "Pensando...";
    bannerResultado.className = "resultado-banner";
    bannerResultado.textContent = "Jo... Ken... Pô!";

    iconeJogador.classList.remove("revelado");
    iconePc.classList.remove("revelado");
    iconeJogador.classList.add("animando");
    iconePc.classList.add("animando");

    try {
        let dados;
        if (modoServidor) {
            const [resp] = await Promise.all([
                fetch(`/api/jogar?jogada=${codigoJogada}`, { method: "POST" }),
                new Promise((resolve) => setTimeout(resolve, 650))
            ]);
            dados = await resp.json();
        } else {
            await new Promise((resolve) => setTimeout(resolve, 650));
            dados = jogarModoNavegador(codigoJogada);
        }

        iconeJogador.classList.remove("animando");
        iconePc.classList.remove("animando");

        const { escolhaJogador, escolhaPc, resultado } = dados.rodada;

        definirSvg(iconeJogador, escolhaJogador);
        definirSvg(iconePc, escolhaPc);
        iconeJogador.classList.add("revelado");
        iconePc.classList.add("revelado");

        textoJogador.textContent = escolhaJogador;
        textoPc.textContent = escolhaPc;

        bannerResultado.className = `resultado-banner ${resultado.toLowerCase()}`;
        if (resultado === "Vitoria") {
            bannerResultado.textContent = "Você Venceu!";
        } else if (resultado === "Derrota") {
            bannerResultado.textContent = "Você Perdeu!";
        } else {
            bannerResultado.textContent = "Empate!";
        }

        renderizarEstado(dados.estado);
    } catch {
        bannerResultado.textContent = "Erro ao processar a jogada.";
    } finally {
        definirBotoesHabilitados(true);
    }
}

botoesJogada.forEach((btn) => {
    btn.addEventListener("click", () => {
        jogar(btn.dataset.jogada);
    });
});

btnSair.addEventListener("click", async () => {
    definirBotoesHabilitados(false);
    btnSair.disabled = true;

    if (modoServidor) {
        try {
            await fetch("/api/sair", { method: "POST" });
        } catch {
            /* Servidor encerra imediatamente */
        }
    }

    bannerResultado.className = "resultado-banner";
    bannerResultado.textContent = "Jogo encerrado! Recarregue a página para jogar novamente.";
});

inicializarIcones();
carregarPlacarInicial();