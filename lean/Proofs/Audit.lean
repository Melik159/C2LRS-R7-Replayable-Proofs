-- SPDX-FileCopyrightText: 2026 Mélik Lemariey
-- SPDX-License-Identifier: Apache-2.0

import RevocationEndToEndR7

#print axioms R7.invalid_management_stutters
#print axioms R7.valid_management_denies_and_requests
#print axioms R7.wrong_identity_cannot_request
#print axioms R7.replayed_counter_cannot_request
#print axioms R7.owned_valid_request_drains
#print axioms R7.failed_output_ack_cannot_retire
#print axioms R7.persistence_failure_is_fail_closed_not_effective
#print axioms R7.committed_reboot_refuses_admission
#print axioms R7.failed_persistence_reboot_is_not_durable
#print axioms R7.effective_is_sticky
#print axioms R7.no_software_handoff_after_effective
#print axioms R7.no_software_handoff_after_effective_trace
#print axioms R7.cleanup_cannot_overtake_effective
#print axioms R7.scheduled_release_retirement_and_commit
#print axioms R7.honest_end_to_end_witness
#print axioms R7.hardware_pending_witness_is_software_effective
