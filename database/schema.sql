-- ============================================================================
-- Schema do Banco de Dados: Pedra, Papel e Tesoura (SQLite)
-- Arquivo: database/schema.sql
-- ============================================================================

-- Tabela principal que armazena o histórico de cada rodada
CREATE TABLE IF NOT EXISTS partidas (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    jogador         TEXT NOT NULL DEFAULT 'Jogador',
    escolha_jogador TEXT NOT NULL CHECK (escolha_jogador IN ('Pedra', 'Papel', 'Tesoura')),
    escolha_pc      TEXT NOT NULL CHECK (escolha_pc IN ('Pedra', 'Papel', 'Tesoura')),
    resultado       TEXT NOT NULL CHECK (resultado IN ('Vitoria', 'Derrota', 'Empate')),
    criado_em       DATETIME NOT NULL DEFAULT (datetime('now', 'localtime'))
);

-- Índice para acelerar buscas e ordenações pelas partidas mais recentes
CREATE INDEX IF NOT EXISTS idx_partidas_criado_em
    ON partidas (criado_em DESC);

-- View (visão) pronta com o resumo do placar geral
-- Facilita muito na hora de o C consultar os totais para enviar ao frontend
CREATE VIEW IF NOT EXISTS vw_placar_geral AS
SELECT
    COUNT(*) AS total_partidas,
    COALESCE(SUM(CASE WHEN resultado = 'Vitoria' THEN 1 ELSE 0 END), 0) AS vitorias,
    COALESCE(SUM(CASE WHEN resultado = 'Derrota' THEN 1 ELSE 0 END), 0) AS derrotas,
    COALESCE(SUM(CASE WHEN resultado = 'Empate'  THEN 1 ELSE 0 END), 0) AS empates
FROM partidas;