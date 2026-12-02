"""Opt in only the pre-retirement fake-farm protocol suites."""
import pytest


@pytest.fixture(autouse=True)
def fake_farm_opt_in(request, monkeypatch):
    # These suites use fake ssh/farm or retained synthetic records, never real hosts.
    if request.module.__name__.split(".")[-1] in {
        "test_functest_farm", "test_farm_node_setup", "test_pc_farm_build", "test_permute_farm",
        "test_permute_sweep", "test_permute_sweep_matrix", "test_autodecomp_farm",
        "test_walk_farm", "test_gate_pytest_farm", "test_release_check",
        "test_san_test", "test_ci_remote", "test_checksummary", "test_reportlint",
        "test_reportlint_packet",
    }:
        monkeypatch.setenv("MML_FARM", "1")
