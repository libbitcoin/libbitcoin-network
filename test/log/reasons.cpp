/**
 * Copyright (c) 2011-2026 libbitcoin developers
 *
 * This file is part of libbitcoin.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "../test.hpp"

BC_AUTO_TEST_SUITE(reasons_tests)

using namespace reasons;

BC_AUTO_TEST_CASE(reasons__to_reason__peer_disconnect__peer_disconnect)
{
    BC_REQUIRE_EQUAL(to_reason(error::peer_disconnect), reason::peer_disconnect);
}

BC_AUTO_TEST_CASE(reasons__to_reason__channel_inactive__timeout)
{
    BC_REQUIRE_EQUAL(to_reason(error::channel_inactive), reason::timeout);
}

BC_AUTO_TEST_CASE(reasons__to_reason__invalid_checksum__protocol_violation)
{
    BC_REQUIRE_EQUAL(to_reason(error::invalid_checksum), reason::protocol_violation);
}

BC_AUTO_TEST_CASE(reasons__to_reason__peer_insufficient__version)
{
    BC_REQUIRE_EQUAL(to_reason(error::peer_insufficient), reason::version);
}

BC_AUTO_TEST_CASE(reasons__to_reason__peer_insufficient_services__version)
{
    BC_REQUIRE_EQUAL(to_reason(error::peer_insufficient_services), reason::version);
}

BC_AUTO_TEST_CASE(reasons__to_reason__connection_refused__connect)
{
    BC_REQUIRE_EQUAL(to_reason(error::connection_refused), reason::connect);
}

BC_AUTO_TEST_CASE(reasons__to_reason__service_suspended__service_stopped)
{
    BC_REQUIRE_EQUAL(to_reason(error::service_suspended), reason::service_stopped);
}

BC_AUTO_TEST_CASE(reasons__to_reason__ungrouped_network_code__other_network)
{
    BC_REQUIRE_EQUAL(to_reason(error::file_load), reason::other_network);
}

BC_AUTO_TEST_CASE(reasons__to_reason__block_error__consensus)
{
    BC_REQUIRE_EQUAL(to_reason(system::error::invalid_proof_of_work), reason::consensus);
}

BC_AUTO_TEST_CASE(reasons__to_reason__unmapped_category__other)
{
    BC_REQUIRE_EQUAL(to_reason(system::error::not_found), reason::other);
}

BC_AUTO_TEST_CASE(reasons__to_string__first_and_last__expected)
{
    BC_REQUIRE_EQUAL(to_string(reason::peer_disconnect), "peer_disconnect");
    BC_REQUIRE_EQUAL(to_string(reason::other), "other");
}

BC_AUTO_TEST_SUITE_END()
