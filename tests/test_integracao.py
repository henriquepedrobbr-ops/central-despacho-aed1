"""Testes de integração da Central de Despacho.

Execute com: python -m unittest discover -s tests -p "test_*.py" -v
Os testes usam central(.exe) e gerador(.exe) já compilados na raiz do projeto.
"""
from pathlib import Path
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]
TIMEOUT_SECONDS = 90


def executable(stem: str) -> Path:
    for suffix in (".exe", ""):
        candidate = ROOT / f"{stem}{suffix}"
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(f"Executável ausente: {stem}; compile o projeto antes dos testes")


def run_central(script: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        [str(executable("central"))],
        input=script,
        text=True,
        capture_output=True,
        errors="replace",
        cwd=ROOT,
        timeout=TIMEOUT_SECONDS,
        check=False,
    )


def setup_script(installations, teams) -> list[str]:
    """Monta os cadastros usando os menus públicos do programa."""
    lines = ["3", "1"]  # Gestão -> Instalações
    for uc, name, kind in installations:
        lines.extend(("1", str(uc), name, str(kind)))
    lines.extend(("0", "2"))  # volta à gestão -> Equipes
    for name, kind in teams:
        lines.extend(("1", name, str(kind)))
    lines.extend(("0", "0"))  # volta à gestão -> menu principal
    return lines


class IntegrationTests(unittest.TestCase):
    def test_prioridade_fifo_e_cancelamento(self):
        lines = setup_script(
            [(101, "Casa 101", 1), (202, "Hospital 202", 4),
             (303, "Casa 303", 1), (304, "Casa 304", 1)],
            [("Rede", 2), ("Linha Viva", 1)],
        )
        lines.append("1")  # Fase de abertura
        for uc, kind in [(101, 2), (202, 2), (303, 1), (304, 1)]:
            lines.extend(("1", str(uc), str(kind)))
        lines.extend(("4", "3", "303", "4", "3", "304", "4",
                      "3", "202", "4", "3", "101", "4", "0"))
        lines.append("0")

        result = run_central("\n".join(lines) + "\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        output = result.stdout
        expected_order = [
            "Urgencia 1] UC: 303",  # risco à vida vem primeiro
            "Urgencia 1] UC: 304",  # FIFO entre chamados de mesma urgência
            "Urgencia 2] UC: 202",  # serviço essencial
            "Urgencia 3] UC: 101",  # demais casos
            "Nao ha chamados aguardando na fila.",
        ]
        positions = [output.find(text) for text in expected_order]
        self.assertTrue(all(pos >= 0 for pos in positions),
                        f"Não encontrei todos os estados esperados: {positions}\n{output[-5000:]}")
        self.assertEqual(positions, sorted(positions),
                         "A fila não respeitou a prioridade/FIFO ou o cancelamento")

    def test_sem_equipe_compativel_mantem_chamado_na_fila(self):
        lines = setup_script([(410, "Casa 410", 1)], [("Rede", 2)])
        lines.extend(("1", "1", "410", "1", "0",  # abre fio caído
                      "2", "1", "1", "0",        # tenta despachar
                      "1", "4", "0", "0"))       # consulta fila e sai
        result = run_central("\n".join(lines) + "\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Nenhuma equipe disponivel com a especialidade adequada", result.stdout)
        self.assertIn("UC 410", result.stdout)

    def test_fluxos_gerados_em_varias_sementes(self):
        generator = executable("gerador")
        for seed in (1, 7, 123):
            with self.subTest(seed=seed):
                generated = subprocess.run(
                    [str(generator), "30", "4", "20", str(seed)],
                    text=True, capture_output=True, errors="replace",
                    cwd=ROOT, timeout=TIMEOUT_SECONDS, check=False,
                )
                self.assertEqual(generated.returncode, 0, generated.stderr)
                result = run_central(generated.stdout)
                self.assertEqual(result.returncode, 0, result.stderr)
                for message in (
                    "Chamado aberto com sucesso",
                    "Ja existe uma solicitacao",
                    "Equipe despachada com sucesso",
                    "registrado no historico",
                    "Encerrando o sistema e liberando memoria",
                ):
                    self.assertIn(message, result.stdout,
                                  f"seed={seed}: faltou {message!r}")

    def test_eof_durante_cadastro_encerra_sem_travar(self):
        result = run_central("3\n1\n1\n12345\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Encerrando o sistema e liberando memoria", result.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)

