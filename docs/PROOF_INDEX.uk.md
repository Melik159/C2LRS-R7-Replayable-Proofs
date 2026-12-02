<!-- SPDX-FileCopyrightText: 2026 Mélik Lemariey -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Покажчик доказів

[English](PROOF_INDEX.md) · [Français](PROOF_INDEX.fr.md) ·
[Українська](PROOF_INDEX.uk.md)

Наведені ідентифікатори перевіряються за фактичним виводом аудиту аксіом Lean
або іменованих тверджень ESBMC. Самого документального підрахунку недостатньо.

## Модель R7 наскрізного відкликання

Тринадцять теорем властивостей:

1. `R7.invalid_management_stutters`
2. `R7.valid_management_denies_and_requests`
3. `R7.wrong_identity_cannot_request`
4. `R7.replayed_counter_cannot_request`
5. `R7.owned_valid_request_drains`
6. `R7.failed_output_ack_cannot_retire`
7. `R7.persistence_failure_is_fail_closed_not_effective`
8. `R7.committed_reboot_refuses_admission`
9. `R7.effective_is_sticky`
10. `R7.no_software_handoff_after_effective`
11. `R7.no_software_handoff_after_effective_trace`
12. `R7.cleanup_cannot_overtake_effective`
13. `R7.scheduled_release_retirement_and_commit`

Три свідки або коректні контрприклади:

1. `R7.failed_persistence_reboot_is_not_durable`
2. `R7.honest_end_to_end_witness`
3. `R7.hardware_pending_witness_is_software_effective`

## Модель R7 покриття виходів RC

Дванадцять теорем властивостей:

1. `R7.RcOutputCoverage.path_enumeration_complete`
2. `R7.RcOutputCoverage.stale_generation_stutters`
3. `R7.RcOutputCoverage.zero_generation_stutters`
4. `R7.RcOutputCoverage.wrong_session_stutters`
5. `R7.RcOutputCoverage.effective_denies_every_path`
6. `R7.RcOutputCoverage.effective_is_sticky`
7. `R7.RcOutputCoverage.no_handoff_after_effective_trace`
8. `R7.RcOutputCoverage.current_authorized_command_handoffs_once`
9. `R7.RcOutputCoverage.serial_gate_refines_abstract_acceptance`
10. `R7.RcOutputCoverage.servo_gate_refines_abstract_acceptance`
11. `R7.RcOutputCoverage.denied_runtime_blocks_concrete_serial`
12. `R7.RcOutputCoverage.denied_runtime_blocks_concrete_servo`

## Негативні перевірки Lean

`Negative.lean.txt` містить п'ять хибних тверджень. Коректний запуск вимагає
відхилення всіх п'яти: неавтентифіковане відкликання, неповне завершення
виходів, помилку стійкості як ефективне відкликання, програмне завершення як
фізичне скасування та волатильну помилку як довговічну після перезапуску.

## Контракти C++

| Група | Ідентифікатори | Кількість | Включена межа реалізації |
|---|---:|---:|---|
| Виконання та стійкість | `R7C01`–`R7C17` | 17 | Реальні тіла запиту, завершення виходів і сервісу стійкості |
| Конвеєр уточнення | `R7R01`–`R7R09` | 9 | Класи публікації/завершення з явною абстракцією виходів |
| Запис відкликання | `R7S01`–`R7S04` | 4 | Реальна реалізація кодування/декодування запису |

Усі 30 ідентифікаторів мають пройти в обох моделях слів ESBMC. Індивідуальну
простежуваність наведено у `provenance/PROPERTIES.json` і
`docs/CLAIMS_TO_EVIDENCE.csv`.

## Спостережені стандартні аксіоми

Аудит R7 дозволяє лише спостережені стандартні аксіоми Lean `propext` та
`Quot.sound`. Перевірка завершується помилкою за наявності `sorryAx`,
`Classical.choice` або аксіоми проєкту.

