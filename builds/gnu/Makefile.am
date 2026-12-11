###############################################################################
#  Copyright (c) 2014-2026 libbitcoin-network developers (see COPYING).
#
#         GENERATED SOURCE CODE, DO NOT EDIT EXCEPT EXPERIMENTALLY
#
###############################################################################

# Automake settings.
#==============================================================================
# Look for macros in the 'm4' subdirectory.
#------------------------------------------------------------------------------
ACLOCAL_AMFLAGS = -I m4

# Distribute data.
#==============================================================================
# files => ${pkgconfigdir}
#------------------------------------------------------------------------------
pkgconfig_DATA = \
    libbitcoin-network.pc

# files => ${docdir}
#------------------------------------------------------------------------------
doc_DATA = \
    AUTHORS \
    ../../COPYING \
    ChangeLog \
    INSTALL \
    NEWS \
    README

# Libraries.
#==============================================================================
# Target library 'src/libbitcoin-network.la'
#------------------------------------------------------------------------------
lib_LTLIBRARIES = src/libbitcoin-network.la

src_libbitcoin_network_la_LIBS = src/libbitcoin-network.la

src_libbitcoin_network_la_CPPFLAGS = \
    -I${top_builddir}/include \
    -I${srcdir}/../../include \
    ${libbitcoin_system_BUILD_CPPFLAGS}

src_libbitcoin_network_la_LDFLAGS = \
    ${libbitcoin_system_LDFLAGS}

src_libbitcoin_network_la_LIBADD = \
    ${libbitcoin_system_LIBS}

src_libbitcoin_network_la_SOURCES = \
    ${srcdir}/../../src/define.cpp \
    ${srcdir}/../../src/error.cpp \
    ${srcdir}/../../src/net.cpp \
    ${srcdir}/../../src/settings.cpp \
    ${srcdir}/../../src/async/thread.cpp \
    ${srcdir}/../../src/async/threadpool.cpp \
    ${srcdir}/../../src/async/time.cpp \
    ${srcdir}/../../src/broadcast/diagnostics.cpp \
    ${srcdir}/../../src/broadcast/terminator.cpp \
    ${srcdir}/../../src/channels/channel.cpp \
    ${srcdir}/../../src/channels/channel_http.cpp \
    ${srcdir}/../../src/channels/channel_peer.cpp \
    ${srcdir}/../../src/channels/channel_sl.cpp \
    ${srcdir}/../../src/channels/channel_sv2.cpp \
    ${srcdir}/../../src/channels/channel_udp.cpp \
    ${srcdir}/../../src/config/address.cpp \
    ${srcdir}/../../src/config/authority.cpp \
    ${srcdir}/../../src/config/credential.cpp \
    ${srcdir}/../../src/config/endpoint.cpp \
    ${srcdir}/../../src/config/utilities.cpp \
    ${srcdir}/../../src/io/backend.cpp \
    ${srcdir}/../../src/io/backend_posix.cpp \
    ${srcdir}/../../src/io/backend_windows.cpp \
    ${srcdir}/../../src/io/context.cpp \
    ${srcdir}/../../src/io/native.cpp \
    ${srcdir}/../../src/io/scheduler.cpp \
    ${srcdir}/../../src/io/serial.cpp \
    ${srcdir}/../../src/io/serial_linux.cpp \
    ${srcdir}/../../src/io/socket.cpp \
    ${srcdir}/../../src/io/steady_timer.cpp \
    ${srcdir}/../../src/log/capture.cpp \
    ${srcdir}/../../src/log/logger.cpp \
    ${srcdir}/../../src/log/reasons.cpp \
    ${srcdir}/../../src/log/reporter.cpp \
    ${srcdir}/../../src/messages/http_body.cpp \
    ${srcdir}/../../src/messages/http/codings.cpp \
    ${srcdir}/../../src/messages/http/fields.cpp \
    ${srcdir}/../../src/messages/http/file.cpp \
    ${srcdir}/../../src/messages/http/flat_buffer.cpp \
    ${srcdir}/../../src/messages/http/header.cpp \
    ${srcdir}/../../src/messages/http/parser.cpp \
    ${srcdir}/../../src/messages/http/serializer.cpp \
    ${srcdir}/../../src/messages/http/enums/coding.cpp \
    ${srcdir}/../../src/messages/http/enums/field.cpp \
    ${srcdir}/../../src/messages/http/enums/media_type.cpp \
    ${srcdir}/../../src/messages/http/enums/status.cpp \
    ${srcdir}/../../src/messages/http/enums/target.cpp \
    ${srcdir}/../../src/messages/http/enums/verb.cpp \
    ${srcdir}/../../src/messages/peer/body.cpp \
    ${srcdir}/../../src/messages/peer/message.cpp \
    ${srcdir}/../../src/messages/peer/detail/address.cpp \
    ${srcdir}/../../src/messages/peer/detail/address_item.cpp \
    ${srcdir}/../../src/messages/peer/detail/address_v2.cpp \
    ${srcdir}/../../src/messages/peer/detail/alert.cpp \
    ${srcdir}/../../src/messages/peer/detail/alert_item.cpp \
    ${srcdir}/../../src/messages/peer/detail/block.cpp \
    ${srcdir}/../../src/messages/peer/detail/bloom_filter_add.cpp \
    ${srcdir}/../../src/messages/peer/detail/bloom_filter_clear.cpp \
    ${srcdir}/../../src/messages/peer/detail/bloom_filter_load.cpp \
    ${srcdir}/../../src/messages/peer/detail/client_filter.cpp \
    ${srcdir}/../../src/messages/peer/detail/client_filter_checkpoint.cpp \
    ${srcdir}/../../src/messages/peer/detail/client_filter_headers.cpp \
    ${srcdir}/../../src/messages/peer/detail/compact_block.cpp \
    ${srcdir}/../../src/messages/peer/detail/compact_block_item.cpp \
    ${srcdir}/../../src/messages/peer/detail/compact_transactions.cpp \
    ${srcdir}/../../src/messages/peer/detail/fee_filter.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_address.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_blocks.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_client_filter_checkpoint.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_client_filter_headers.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_client_filters.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_compact_transactions.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_data.cpp \
    ${srcdir}/../../src/messages/peer/detail/get_headers.cpp \
    ${srcdir}/../../src/messages/peer/detail/headers.cpp \
    ${srcdir}/../../src/messages/peer/detail/heading.cpp \
    ${srcdir}/../../src/messages/peer/detail/inventory.cpp \
    ${srcdir}/../../src/messages/peer/detail/inventory_item.cpp \
    ${srcdir}/../../src/messages/peer/detail/memory_pool.cpp \
    ${srcdir}/../../src/messages/peer/detail/merkle_block.cpp \
    ${srcdir}/../../src/messages/peer/detail/not_found.cpp \
    ${srcdir}/../../src/messages/peer/detail/ping.cpp \
    ${srcdir}/../../src/messages/peer/detail/pong.cpp \
    ${srcdir}/../../src/messages/peer/detail/reject.cpp \
    ${srcdir}/../../src/messages/peer/detail/send_address_v2.cpp \
    ${srcdir}/../../src/messages/peer/detail/send_compact.cpp \
    ${srcdir}/../../src/messages/peer/detail/send_headers.cpp \
    ${srcdir}/../../src/messages/peer/detail/send_transaction_reconciliation.cpp \
    ${srcdir}/../../src/messages/peer/detail/transaction.cpp \
    ${srcdir}/../../src/messages/peer/detail/version.cpp \
    ${srcdir}/../../src/messages/peer/detail/version_acknowledge.cpp \
    ${srcdir}/../../src/messages/peer/detail/witness_tx_id_relay.cpp \
    ${srcdir}/../../src/messages/rpc/body.cpp \
    ${srcdir}/../../src/messages/rpc/model.cpp \
    ${srcdir}/../../src/messages/rpc/size.cpp \
    ${srcdir}/../../src/messages/sl/body.cpp \
    ${srcdir}/../../src/messages/sl/types.cpp \
    ${srcdir}/../../src/messages/sl/detail/mining_job.cpp \
    ${srcdir}/../../src/messages/sl/detail/register_request.cpp \
    ${srcdir}/../../src/messages/sl/detail/register_response.cpp \
    ${srcdir}/../../src/messages/sl/detail/set_target.cpp \
    ${srcdir}/../../src/messages/sl/detail/share_response.cpp \
    ${srcdir}/../../src/messages/sl/detail/submit_share.cpp \
    ${srcdir}/../../src/messages/sv2/body.cpp \
    ${srcdir}/../../src/messages/sv2/heading.cpp \
    ${srcdir}/../../src/messages/sv2/types.cpp \
    ${srcdir}/../../src/messages/sv2/detail/channel_endpoint_changed.cpp \
    ${srcdir}/../../src/messages/sv2/detail/close_channel.cpp \
    ${srcdir}/../../src/messages/sv2/detail/new_extended_mining_job.cpp \
    ${srcdir}/../../src/messages/sv2/detail/new_mining_job.cpp \
    ${srcdir}/../../src/messages/sv2/detail/open_extended_mining_channel.cpp \
    ${srcdir}/../../src/messages/sv2/detail/open_extended_mining_channel_success.cpp \
    ${srcdir}/../../src/messages/sv2/detail/open_mining_channel_error.cpp \
    ${srcdir}/../../src/messages/sv2/detail/open_standard_mining_channel.cpp \
    ${srcdir}/../../src/messages/sv2/detail/open_standard_mining_channel_success.cpp \
    ${srcdir}/../../src/messages/sv2/detail/reconnect.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_custom_mining_job.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_custom_mining_job_error.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_custom_mining_job_success.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_extranonce_prefix.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_group_channel.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_new_prev_hash.cpp \
    ${srcdir}/../../src/messages/sv2/detail/set_target.cpp \
    ${srcdir}/../../src/messages/sv2/detail/setup_connection.cpp \
    ${srcdir}/../../src/messages/sv2/detail/setup_connection_error.cpp \
    ${srcdir}/../../src/messages/sv2/detail/setup_connection_success.cpp \
    ${srcdir}/../../src/messages/sv2/detail/submit_shares_error.cpp \
    ${srcdir}/../../src/messages/sv2/detail/submit_shares_extended.cpp \
    ${srcdir}/../../src/messages/sv2/detail/submit_shares_standard.cpp \
    ${srcdir}/../../src/messages/sv2/detail/submit_shares_success.cpp \
    ${srcdir}/../../src/messages/sv2/detail/update_channel.cpp \
    ${srcdir}/../../src/messages/sv2/detail/update_channel_error.cpp \
    ${srcdir}/../../src/net/acceptor.cpp \
    ${srcdir}/../../src/net/acceptor_sam.cpp \
    ${srcdir}/../../src/net/connector.cpp \
    ${srcdir}/../../src/net/connector_socks.cpp \
    ${srcdir}/../../src/net/deadline.cpp \
    ${srcdir}/../../src/net/hosts.cpp \
    ${srcdir}/../../src/net/proxy.cpp \
    ${srcdir}/../../src/net/proxy_actions.cpp \
    ${srcdir}/../../src/net/proxy_queue.cpp \
    ${srcdir}/../../src/net/socket.cpp \
    ${srcdir}/../../src/net/socket_body.cpp \
    ${srcdir}/../../src/net/socket_connect.cpp \
    ${srcdir}/../../src/net/socket_http.cpp \
    ${srcdir}/../../src/net/socket_peer.cpp \
    ${srcdir}/../../src/net/socket_rpc.cpp \
    ${srcdir}/../../src/net/socket_stop.cpp \
    ${srcdir}/../../src/net/socket_tcp.cpp \
    ${srcdir}/../../src/net/socket_ws.cpp \
    ${srcdir}/../../src/net/socket_zmtp.cpp \
    ${srcdir}/../../src/noise/certificate.cpp \
    ${srcdir}/../../src/noise/cipher.cpp \
    ${srcdir}/../../src/noise/context.cpp \
    ${srcdir}/../../src/noise/stream.cpp \
    ${srcdir}/../../src/p2ps/cipher.cpp \
    ${srcdir}/../../src/p2ps/stream.cpp \
    ${srcdir}/../../src/protocols/protocol.cpp \
    ${srcdir}/../../src/protocols/protocol_address_in_209.cpp \
    ${srcdir}/../../src/protocols/protocol_address_in_70016.cpp \
    ${srcdir}/../../src/protocols/protocol_address_out_209.cpp \
    ${srcdir}/../../src/protocols/protocol_address_out_70016.cpp \
    ${srcdir}/../../src/protocols/protocol_alert_311.cpp \
    ${srcdir}/../../src/protocols/protocol_http.cpp \
    ${srcdir}/../../src/protocols/protocol_peer.cpp \
    ${srcdir}/../../src/protocols/protocol_ping_106.cpp \
    ${srcdir}/../../src/protocols/protocol_ping_60001.cpp \
    ${srcdir}/../../src/protocols/protocol_reject_70002.cpp \
    ${srcdir}/../../src/protocols/protocol_seed_209.cpp \
    ${srcdir}/../../src/protocols/protocol_seed_70016.cpp \
    ${srcdir}/../../src/protocols/protocol_version_106.cpp \
    ${srcdir}/../../src/protocols/protocol_version_70001.cpp \
    ${srcdir}/../../src/protocols/protocol_version_70002.cpp \
    ${srcdir}/../../src/protocols/protocol_version_70014.cpp \
    ${srcdir}/../../src/protocols/protocol_version_70016.cpp \
    ${srcdir}/../../src/sessions/session.cpp \
    ${srcdir}/../../src/sessions/session_inbound.cpp \
    ${srcdir}/../../src/sessions/session_manual.cpp \
    ${srcdir}/../../src/sessions/session_outbound.cpp \
    ${srcdir}/../../src/sessions/session_peer.cpp \
    ${srcdir}/../../src/sessions/session_seed.cpp \
    ${srcdir}/../../src/sessions/session_server.cpp \
    ${srcdir}/../../src/sessions/session_udp.cpp \
    ${srcdir}/../../src/tls/client.cpp \
    ${srcdir}/../../src/tls/codec.cpp \
    ${srcdir}/../../src/tls/connection.cpp \
    ${srcdir}/../../src/tls/context.cpp \
    ${srcdir}/../../src/tls/record.cpp \
    ${srcdir}/../../src/tls/schedule.cpp \
    ${srcdir}/../../src/tls/server.cpp \
    ${srcdir}/../../src/tls/stream.cpp \
    ${srcdir}/../../src/tor/cell.cpp \
    ${srcdir}/../../src/tor/certificate.cpp \
    ${srcdir}/../../src/tor/link.cpp \
    ${srcdir}/../../src/ws/frame.cpp \
    ${srcdir}/../../src/ws/handshake.cpp \
    ${srcdir}/../../src/ws/reader.cpp \
    ${srcdir}/../../src/zmtp/cipher.cpp \
    ${srcdir}/../../src/zmtp/context.cpp \
    ${srcdir}/../../src/zmtp/stream.cpp

nodist_src_libbitcoin_network_la_SOURCES = \
    src/version.cpp

src/version.cpp: FORCE
	@${MKDIR_P} src
	@commit=`git -C ${srcdir} rev-parse HEAD 2>/dev/null || echo unknown`; \
	height=`git -C ${srcdir} rev-list --count HEAD 2>/dev/null || echo 0`; \
	if git -C ${srcdir} status --porcelain 2>/dev/null | grep -q . ; then dirty=1; else dirty=0; fi; \
	sed -e "s|[@]LIBBITCOIN_VERSION_MAJOR[@]|${LIBBITCOIN_VERSION_MAJOR}|g" \
	    -e "s|[@]LIBBITCOIN_VERSION_MINOR[@]|${LIBBITCOIN_VERSION_MINOR}|g" \
	    -e "s|[@]LIBBITCOIN_VERSION_PATCH[@]|$$height|g" \
	    -e "s|[@]GIT_COMMIT_HASH[@]|$$commit|g" \
	    -e "s|[@]GIT_DIRTY[@]|$$dirty|g" \
	    ${srcdir}/../../src/version.cpp.in > $@.tmp; \
	if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

FORCE:

include_bitcoindir = \
    ${includedir}/bitcoin

include_bitcoin_HEADERS = \
    ${srcdir}/../../include/bitcoin/network.hpp

include_bitcoin_networkdir = \
    ${includedir}/bitcoin/network

include_bitcoin_network_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/define.hpp \
    ${srcdir}/../../include/bitcoin/network/error.hpp \
    ${srcdir}/../../include/bitcoin/network/have.hpp \
    ${srcdir}/../../include/bitcoin/network/net.hpp \
    ${srcdir}/../../include/bitcoin/network/preprocessor.hpp \
    ${srcdir}/../../include/bitcoin/network/settings.hpp \
    include/bitcoin/network/version.hpp

include_bitcoin_network_asyncdir = \
    ${includedir}/bitcoin/network/async

include_bitcoin_network_async_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/async/async.hpp \
    ${srcdir}/../../include/bitcoin/network/async/desubscriber.hpp \
    ${srcdir}/../../include/bitcoin/network/async/enable_shared_from_base.hpp \
    ${srcdir}/../../include/bitcoin/network/async/handlers.hpp \
    ${srcdir}/../../include/bitcoin/network/async/subscriber.hpp \
    ${srcdir}/../../include/bitcoin/network/async/thread.hpp \
    ${srcdir}/../../include/bitcoin/network/async/threadpool.hpp \
    ${srcdir}/../../include/bitcoin/network/async/time.hpp \
    ${srcdir}/../../include/bitcoin/network/async/unsubscriber.hpp

include_bitcoin_network_async_racesdir = \
    ${includedir}/bitcoin/network/async/races

include_bitcoin_network_async_races_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/async/races/race_all.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/race_any.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/race_quality.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/race_speed.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/race_unity.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/race_volume.hpp \
    ${srcdir}/../../include/bitcoin/network/async/races/races.hpp

include_bitcoin_network_broadcastdir = \
    ${includedir}/bitcoin/network/broadcast

include_bitcoin_network_broadcast_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/broadcast/broadcast.hpp \
    ${srcdir}/../../include/bitcoin/network/broadcast/diagnostics.hpp \
    ${srcdir}/../../include/bitcoin/network/broadcast/terminator.hpp \
    ${srcdir}/../../include/bitcoin/network/broadcast/wire_block.hpp \
    ${srcdir}/../../include/bitcoin/network/broadcast/wire_tx.hpp

include_bitcoin_network_channelsdir = \
    ${includedir}/bitcoin/network/channels

include_bitcoin_network_channels_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/channels/channel.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_http.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_peer.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_rpc.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_sl.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_sv2.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channel_udp.hpp \
    ${srcdir}/../../include/bitcoin/network/channels/channels.hpp

include_bitcoin_network_configdir = \
    ${includedir}/bitcoin/network/config

include_bitcoin_network_config_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/config/address.hpp \
    ${srcdir}/../../include/bitcoin/network/config/address_type.hpp \
    ${srcdir}/../../include/bitcoin/network/config/authority.hpp \
    ${srcdir}/../../include/bitcoin/network/config/config.hpp \
    ${srcdir}/../../include/bitcoin/network/config/credential.hpp \
    ${srcdir}/../../include/bitcoin/network/config/endpoint.hpp \
    ${srcdir}/../../include/bitcoin/network/config/utilities.hpp

include_bitcoin_network_impl_asyncdir = \
    ${includedir}/bitcoin/network/impl/async

include_bitcoin_network_impl_async_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/async/desubscriber.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/enable_shared_from_base.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/subscriber.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/unsubscriber.ipp

include_bitcoin_network_impl_async_racesdir = \
    ${includedir}/bitcoin/network/impl/async/races

include_bitcoin_network_impl_async_races_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_all.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_any.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_quality.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_speed.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_unity.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/async/races/race_volume.ipp

include_bitcoin_network_impl_channelsdir = \
    ${includedir}/bitcoin/network/impl/channels

include_bitcoin_network_impl_channels_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/channels/channel_rpc.ipp

include_bitcoin_network_impl_iodir = \
    ${includedir}/bitcoin/network/impl/io

include_bitcoin_network_impl_io_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/io/operations.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/io/serial.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/io/socket.ipp

include_bitcoin_network_impl_messagesdir = \
    ${includedir}/bitcoin/network/impl/messages

include_bitcoin_network_impl_messages_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/messages/json_body.ipp

include_bitcoin_network_impl_messages_httpdir = \
    ${includedir}/bitcoin/network/impl/messages/http

include_bitcoin_network_impl_messages_http_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/messages/http/operations.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/messages/http/parser.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/messages/http/serializer.ipp

include_bitcoin_network_impl_messages_rpcdir = \
    ${includedir}/bitcoin/network/impl/messages/rpc

include_bitcoin_network_impl_messages_rpc_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/messages/rpc/broadcaster.ipp \
    ${srcdir}/../../include/bitcoin/network/impl/messages/rpc/dispatcher.ipp

include_bitcoin_network_impl_noisedir = \
    ${includedir}/bitcoin/network/impl/noise

include_bitcoin_network_impl_noise_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/noise/stream.ipp

include_bitcoin_network_impl_protocolsdir = \
    ${includedir}/bitcoin/network/impl/protocols

include_bitcoin_network_impl_protocols_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/protocols/protocol_rpc.ipp

include_bitcoin_network_impl_tlsdir = \
    ${includedir}/bitcoin/network/impl/tls

include_bitcoin_network_impl_tls_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/tls/stream.ipp

include_bitcoin_network_impl_wsdir = \
    ${includedir}/bitcoin/network/impl/ws

include_bitcoin_network_impl_ws_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/impl/ws/client.ipp

include_bitcoin_network_interfacesdir = \
    ${includedir}/bitcoin/network/interfaces

include_bitcoin_network_interfaces_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/interfaces/http.hpp \
    ${srcdir}/../../include/bitcoin/network/interfaces/interfaces.hpp \
    ${srcdir}/../../include/bitcoin/network/interfaces/peer_broadcast.hpp \
    ${srcdir}/../../include/bitcoin/network/interfaces/peer_dispatch.hpp \
    ${srcdir}/../../include/bitcoin/network/interfaces/sl_dispatch.hpp \
    ${srcdir}/../../include/bitcoin/network/interfaces/sv2_dispatch.hpp

include_bitcoin_network_iodir = \
    ${includedir}/bitcoin/network/io

include_bitcoin_network_io_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/io/buffer.hpp \
    ${srcdir}/../../include/bitcoin/network/io/context.hpp \
    ${srcdir}/../../include/bitcoin/network/io/io.hpp \
    ${srcdir}/../../include/bitcoin/network/io/operations.hpp \
    ${srcdir}/../../include/bitcoin/network/io/serial.hpp \
    ${srcdir}/../../include/bitcoin/network/io/socket.hpp \
    ${srcdir}/../../include/bitcoin/network/io/steady_timer.hpp \
    ${srcdir}/../../include/bitcoin/network/io/strand.hpp

include_bitcoin_network_logdir = \
    ${includedir}/bitcoin/network/log

include_bitcoin_network_log_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/log/capture.hpp \
    ${srcdir}/../../include/bitcoin/network/log/levels.hpp \
    ${srcdir}/../../include/bitcoin/network/log/log.hpp \
    ${srcdir}/../../include/bitcoin/network/log/logger.hpp \
    ${srcdir}/../../include/bitcoin/network/log/reasons.hpp \
    ${srcdir}/../../include/bitcoin/network/log/reporter.hpp \
    ${srcdir}/../../include/bitcoin/network/log/timer.hpp \
    ${srcdir}/../../include/bitcoin/network/log/tracker.hpp

include_bitcoin_network_messagesdir = \
    ${includedir}/bitcoin/network/messages

include_bitcoin_network_messages_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/http_body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http_method.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/indirect.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/json_body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/messages.hpp

include_bitcoin_network_messages_httpdir = \
    ${includedir}/bitcoin/network/messages/http

include_bitcoin_network_messages_http_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/http/bodies.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/codings.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/fields.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/file.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/flat_buffer.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/header.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/http.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/message.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/operations.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/parser.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/serializer.hpp

include_bitcoin_network_messages_http_enumsdir = \
    ${includedir}/bitcoin/network/messages/http/enums

include_bitcoin_network_messages_http_enums_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/coding.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/field.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/magic_numbers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/media_type.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/status.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/target.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/http/enums/verb.hpp

include_bitcoin_network_messages_peerdir = \
    ${includedir}/bitcoin/network/messages/peer

include_bitcoin_network_messages_peer_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/peer/body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/heading.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/message.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/peer.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/registry.hpp

include_bitcoin_network_messages_peer_detaildir = \
    ${includedir}/bitcoin/network/messages/peer/detail

include_bitcoin_network_messages_peer_detail_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/address.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/address_item.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/address_v2.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/alert.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/alert_item.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/block.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/bloom_filter_add.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/bloom_filter_clear.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/bloom_filter_load.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/client_filter.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/client_filter_checkpoint.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/client_filter_headers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/compact_block.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/compact_block_item.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/compact_transactions.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/fee_filter.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_address.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_blocks.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_client_filter_checkpoint.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_client_filter_headers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_client_filters.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_compact_transactions.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_data.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/get_headers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/headers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/inventory.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/inventory_item.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/memory_pool.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/merkle_block.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/not_found.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/ping.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/pong.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/reject.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/send_address_v2.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/send_compact.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/send_headers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/send_transaction_reconciliation.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/transaction.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/version.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/version_acknowledge.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/detail/witness_tx_id_relay.hpp

include_bitcoin_network_messages_peer_enumsdir = \
    ${includedir}/bitcoin/network/messages/peer/enums

include_bitcoin_network_messages_peer_enums_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/peer/enums/identifiers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/enums/level.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/enums/magic_numbers.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/peer/enums/service.hpp

include_bitcoin_network_messages_rpcdir = \
    ${includedir}/bitcoin/network/messages/rpc

include_bitcoin_network_messages_rpc_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/any.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/broadcaster.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/dispatcher.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/method.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/model.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/publish.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/rpc.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/size.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/streamable.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/types.hpp

include_bitcoin_network_messages_rpc_enumsdir = \
    ${includedir}/bitcoin/network/messages/rpc/enums

include_bitcoin_network_messages_rpc_enums_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/enums/grouping.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/rpc/enums/version.hpp

include_bitcoin_network_messages_sldir = \
    ${includedir}/bitcoin/network/messages/sl

include_bitcoin_network_messages_sl_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sl/body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/message.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/registry.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/sl.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/types.hpp

include_bitcoin_network_messages_sl_detaildir = \
    ${includedir}/bitcoin/network/messages/sl/detail

include_bitcoin_network_messages_sl_detail_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/mining_job.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/register_request.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/register_response.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/set_target.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/share_response.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sl/detail/submit_share.hpp

include_bitcoin_network_messages_sl_enumsdir = \
    ${includedir}/bitcoin/network/messages/sl/enums

include_bitcoin_network_messages_sl_enums_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sl/enums/identifiers.hpp

include_bitcoin_network_messages_sv2dir = \
    ${includedir}/bitcoin/network/messages/sv2

include_bitcoin_network_messages_sv2_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/body.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/heading.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/message.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/registry.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/sv2.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/types.hpp

include_bitcoin_network_messages_sv2_detaildir = \
    ${includedir}/bitcoin/network/messages/sv2/detail

include_bitcoin_network_messages_sv2_detail_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/channel_endpoint_changed.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/close_channel.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/new_extended_mining_job.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/new_mining_job.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/open_extended_mining_channel.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/open_extended_mining_channel_success.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/open_mining_channel_error.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/open_standard_mining_channel.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/open_standard_mining_channel_success.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/reconnect.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_custom_mining_job.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_custom_mining_job_error.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_custom_mining_job_success.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_extranonce_prefix.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_group_channel.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_new_prev_hash.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/set_target.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/setup_connection.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/setup_connection_error.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/setup_connection_success.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/submit_shares_error.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/submit_shares_extended.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/submit_shares_standard.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/submit_shares_success.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/update_channel.hpp \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/detail/update_channel_error.hpp

include_bitcoin_network_messages_sv2_enumsdir = \
    ${includedir}/bitcoin/network/messages/sv2/enums

include_bitcoin_network_messages_sv2_enums_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/messages/sv2/enums/identifiers.hpp

include_bitcoin_network_netdir = \
    ${includedir}/bitcoin/network/net

include_bitcoin_network_net_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/net/acceptor.hpp \
    ${srcdir}/../../include/bitcoin/network/net/acceptor_sam.hpp \
    ${srcdir}/../../include/bitcoin/network/net/connector.hpp \
    ${srcdir}/../../include/bitcoin/network/net/connector_socks.hpp \
    ${srcdir}/../../include/bitcoin/network/net/deadline.hpp \
    ${srcdir}/../../include/bitcoin/network/net/hosts.hpp \
    ${srcdir}/../../include/bitcoin/network/net/net.hpp \
    ${srcdir}/../../include/bitcoin/network/net/proxy.hpp \
    ${srcdir}/../../include/bitcoin/network/net/socket.hpp

include_bitcoin_network_noisedir = \
    ${includedir}/bitcoin/network/noise

include_bitcoin_network_noise_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/noise/certificate.hpp \
    ${srcdir}/../../include/bitcoin/network/noise/cipher.hpp \
    ${srcdir}/../../include/bitcoin/network/noise/context.hpp \
    ${srcdir}/../../include/bitcoin/network/noise/noise.hpp \
    ${srcdir}/../../include/bitcoin/network/noise/stream.hpp

include_bitcoin_network_p2psdir = \
    ${includedir}/bitcoin/network/p2ps

include_bitcoin_network_p2ps_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/p2ps/cipher.hpp \
    ${srcdir}/../../include/bitcoin/network/p2ps/context.hpp \
    ${srcdir}/../../include/bitcoin/network/p2ps/p2ps.hpp \
    ${srcdir}/../../include/bitcoin/network/p2ps/stream.hpp

include_bitcoin_network_protocolsdir = \
    ${includedir}/bitcoin/network/protocols

include_bitcoin_network_protocols_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_address_in_209.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_address_in_70016.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_address_out_209.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_address_out_70016.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_alert_311.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_http.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_peer.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_ping_106.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_ping_60001.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_reject_70002.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_rpc.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_seed_209.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_seed_70016.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_version_106.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_version_70001.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_version_70002.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_version_70014.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocol_version_70016.hpp \
    ${srcdir}/../../include/bitcoin/network/protocols/protocols.hpp

include_bitcoin_network_sessionsdir = \
    ${includedir}/bitcoin/network/sessions

include_bitcoin_network_sessions_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/sessions/session.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_inbound.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_manual.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_outbound.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_peer.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_seed.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_server.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/session_udp.hpp \
    ${srcdir}/../../include/bitcoin/network/sessions/sessions.hpp

include_bitcoin_network_tlsdir = \
    ${includedir}/bitcoin/network/tls

include_bitcoin_network_tls_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/tls/client.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/codec.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/connection.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/constants.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/context.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/record.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/schedule.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/server.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/stream.hpp \
    ${srcdir}/../../include/bitcoin/network/tls/tls.hpp

include_bitcoin_network_tordir = \
    ${includedir}/bitcoin/network/tor

include_bitcoin_network_tor_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/tor/cell.hpp \
    ${srcdir}/../../include/bitcoin/network/tor/certificate.hpp \
    ${srcdir}/../../include/bitcoin/network/tor/constants.hpp \
    ${srcdir}/../../include/bitcoin/network/tor/link.hpp \
    ${srcdir}/../../include/bitcoin/network/tor/tor.hpp

include_bitcoin_network_wsdir = \
    ${includedir}/bitcoin/network/ws

include_bitcoin_network_ws_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/ws/client.hpp \
    ${srcdir}/../../include/bitcoin/network/ws/frame.hpp \
    ${srcdir}/../../include/bitcoin/network/ws/handshake.hpp \
    ${srcdir}/../../include/bitcoin/network/ws/reader.hpp \
    ${srcdir}/../../include/bitcoin/network/ws/ws.hpp

include_bitcoin_network_zmtpdir = \
    ${includedir}/bitcoin/network/zmtp

include_bitcoin_network_zmtp_HEADERS = \
    ${srcdir}/../../include/bitcoin/network/zmtp/cipher.hpp \
    ${srcdir}/../../include/bitcoin/network/zmtp/context.hpp \
    ${srcdir}/../../include/bitcoin/network/zmtp/role.hpp \
    ${srcdir}/../../include/bitcoin/network/zmtp/stream.hpp \
    ${srcdir}/../../include/bitcoin/network/zmtp/zmtp.hpp

# Tests.
#==============================================================================
# Target test 'test/libbitcoin-network-test'
#------------------------------------------------------------------------------
if WITH_TESTS

check_PROGRAMS = test/libbitcoin-network-test

test_libbitcoin_network_test_CPPFLAGS = \
    -I${top_builddir}/test \
    -I${srcdir}/../../test \
    ${src_libbitcoin_network_la_CPPFLAGS}

test_libbitcoin_network_test_LDFLAGS = \
    ${mingw_program_LDFLAGS} \
    ${src_libbitcoin_network_la_LDFLAGS}

test_libbitcoin_network_test_LDADD = \
    ${src_libbitcoin_network_la_LIBS} \
    ${src_libbitcoin_network_la_LIBADD}

test_libbitcoin_network_test_SOURCES = \
    ${srcdir}/../../test/error.cpp \
    ${srcdir}/../../test/main.cpp \
    ${srcdir}/../../test/net.cpp \
    ${srcdir}/../../test/settings.cpp \
    ${srcdir}/../../test/test.cpp \
    ${srcdir}/../../test/async/desubscriber.cpp \
    ${srcdir}/../../test/async/enable_shared_from_base.cpp \
    ${srcdir}/../../test/async/subscriber.cpp \
    ${srcdir}/../../test/async/thread.cpp \
    ${srcdir}/../../test/async/threadpool.cpp \
    ${srcdir}/../../test/async/time.cpp \
    ${srcdir}/../../test/async/unsubscriber.cpp \
    ${srcdir}/../../test/async/races/race_all.cpp \
    ${srcdir}/../../test/async/races/race_any.cpp \
    ${srcdir}/../../test/async/races/race_quality.cpp \
    ${srcdir}/../../test/async/races/race_speed.cpp \
    ${srcdir}/../../test/async/races/race_unity.cpp \
    ${srcdir}/../../test/async/races/race_volume.cpp \
    ${srcdir}/../../test/broadcast/terminator.cpp \
    ${srcdir}/../../test/broadcast/wire_block.cpp \
    ${srcdir}/../../test/broadcast/wire_tx.cpp \
    ${srcdir}/../../test/channels/channel.cpp \
    ${srcdir}/../../test/channels/channel_http.cpp \
    ${srcdir}/../../test/channels/channel_peer.cpp \
    ${srcdir}/../../test/channels/channel_rpc.cpp \
    ${srcdir}/../../test/channels/channel_sl.cpp \
    ${srcdir}/../../test/channels/channel_sv2.cpp \
    ${srcdir}/../../test/channels/channel_udp.cpp \
    ${srcdir}/../../test/config/address.cpp \
    ${srcdir}/../../test/config/address_type.cpp \
    ${srcdir}/../../test/config/authority.cpp \
    ${srcdir}/../../test/config/credential.cpp \
    ${srcdir}/../../test/config/endpoint.cpp \
    ${srcdir}/../../test/config/utilities.cpp \
    ${srcdir}/../../test/functional/peer.cpp \
    ${srcdir}/../../test/functional/peer_setup_fixture.cpp \
    ${srcdir}/../../test/io/context.cpp \
    ${srcdir}/../../test/io/serial.cpp \
    ${srcdir}/../../test/io/socket.cpp \
    ${srcdir}/../../test/log/logger.cpp \
    ${srcdir}/../../test/log/reasons.cpp \
    ${srcdir}/../../test/log/timer.cpp \
    ${srcdir}/../../test/log/tracker.cpp \
    ${srcdir}/../../test/messages/http_body_reader.cpp \
    ${srcdir}/../../test/messages/http_body_writer.cpp \
    ${srcdir}/../../test/messages/indirect.cpp \
    ${srcdir}/../../test/messages/json_body_reader.cpp \
    ${srcdir}/../../test/messages/json_body_writer.cpp \
    ${srcdir}/../../test/messages/http/codings.cpp \
    ${srcdir}/../../test/messages/http/fields.cpp \
    ${srcdir}/../../test/messages/http/header.cpp \
    ${srcdir}/../../test/messages/http/method.cpp \
    ${srcdir}/../../test/messages/http/parser.cpp \
    ${srcdir}/../../test/messages/http/enums/magic_numbers.cpp \
    ${srcdir}/../../test/messages/http/enums/media_type.cpp \
    ${srcdir}/../../test/messages/http/enums/target.cpp \
    ${srcdir}/../../test/messages/peer/body.cpp \
    ${srcdir}/../../test/messages/peer/heading.cpp \
    ${srcdir}/../../test/messages/peer/message.cpp \
    ${srcdir}/../../test/messages/peer/detail/address.cpp \
    ${srcdir}/../../test/messages/peer/detail/address_item.cpp \
    ${srcdir}/../../test/messages/peer/detail/address_v2.cpp \
    ${srcdir}/../../test/messages/peer/detail/alert.cpp \
    ${srcdir}/../../test/messages/peer/detail/alert_item.cpp \
    ${srcdir}/../../test/messages/peer/detail/block.cpp \
    ${srcdir}/../../test/messages/peer/detail/bloom_filter_add.cpp \
    ${srcdir}/../../test/messages/peer/detail/bloom_filter_clear.cpp \
    ${srcdir}/../../test/messages/peer/detail/bloom_filter_load.cpp \
    ${srcdir}/../../test/messages/peer/detail/client_filter.cpp \
    ${srcdir}/../../test/messages/peer/detail/client_filter_checkpoint.cpp \
    ${srcdir}/../../test/messages/peer/detail/client_filter_headers.cpp \
    ${srcdir}/../../test/messages/peer/detail/compact_block.cpp \
    ${srcdir}/../../test/messages/peer/detail/compact_block_item.cpp \
    ${srcdir}/../../test/messages/peer/detail/compact_transactions.cpp \
    ${srcdir}/../../test/messages/peer/detail/fee_filter.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_address.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_blocks.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_client_filter_checkpoint.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_client_filter_headers.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_client_filters.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_compact_transactions.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_data.cpp \
    ${srcdir}/../../test/messages/peer/detail/get_headers.cpp \
    ${srcdir}/../../test/messages/peer/detail/headers.cpp \
    ${srcdir}/../../test/messages/peer/detail/inventory.cpp \
    ${srcdir}/../../test/messages/peer/detail/inventory_item.cpp \
    ${srcdir}/../../test/messages/peer/detail/memory_pool.cpp \
    ${srcdir}/../../test/messages/peer/detail/merkle_block.cpp \
    ${srcdir}/../../test/messages/peer/detail/not_found.cpp \
    ${srcdir}/../../test/messages/peer/detail/ping.cpp \
    ${srcdir}/../../test/messages/peer/detail/pong.cpp \
    ${srcdir}/../../test/messages/peer/detail/reject.cpp \
    ${srcdir}/../../test/messages/peer/detail/send_address_v2.cpp \
    ${srcdir}/../../test/messages/peer/detail/send_compact.cpp \
    ${srcdir}/../../test/messages/peer/detail/send_headers.cpp \
    ${srcdir}/../../test/messages/peer/detail/send_transaction_reconciliation.cpp \
    ${srcdir}/../../test/messages/peer/detail/transaction.cpp \
    ${srcdir}/../../test/messages/peer/detail/version.cpp \
    ${srcdir}/../../test/messages/peer/detail/version_acknowledge.cpp \
    ${srcdir}/../../test/messages/peer/detail/witness_tx_id_relay.cpp \
    ${srcdir}/../../test/messages/peer/enums/identifier.cpp \
    ${srcdir}/../../test/messages/peer/enums/level.cpp \
    ${srcdir}/../../test/messages/peer/enums/magic_numbers.cpp \
    ${srcdir}/../../test/messages/peer/enums/service.cpp \
    ${srcdir}/../../test/messages/rpc/any.cpp \
    ${srcdir}/../../test/messages/rpc/body_reader.cpp \
    ${srcdir}/../../test/messages/rpc/body_writer.cpp \
    ${srcdir}/../../test/messages/rpc/broadcaster.cpp \
    ${srcdir}/../../test/messages/rpc/dispatcher.cpp \
    ${srcdir}/../../test/messages/rpc/method.cpp \
    ${srcdir}/../../test/messages/rpc/publish.cpp \
    ${srcdir}/../../test/messages/rpc/size.cpp \
    ${srcdir}/../../test/messages/rpc/types.cpp \
    ${srcdir}/../../test/messages/sl/body.cpp \
    ${srcdir}/../../test/messages/sl/message.cpp \
    ${srcdir}/../../test/messages/sl/registry.cpp \
    ${srcdir}/../../test/messages/sl/types.cpp \
    ${srcdir}/../../test/messages/sv2/body.cpp \
    ${srcdir}/../../test/messages/sv2/heading.cpp \
    ${srcdir}/../../test/messages/sv2/registry.cpp \
    ${srcdir}/../../test/messages/sv2/types.cpp \
    ${srcdir}/../../test/messages/sv2/detail/channel_endpoint_changed.cpp \
    ${srcdir}/../../test/messages/sv2/detail/close_channel.cpp \
    ${srcdir}/../../test/messages/sv2/detail/new_extended_mining_job.cpp \
    ${srcdir}/../../test/messages/sv2/detail/new_mining_job.cpp \
    ${srcdir}/../../test/messages/sv2/detail/open_extended_mining_channel.cpp \
    ${srcdir}/../../test/messages/sv2/detail/open_extended_mining_channel_success.cpp \
    ${srcdir}/../../test/messages/sv2/detail/open_mining_channel_error.cpp \
    ${srcdir}/../../test/messages/sv2/detail/open_standard_mining_channel.cpp \
    ${srcdir}/../../test/messages/sv2/detail/open_standard_mining_channel_success.cpp \
    ${srcdir}/../../test/messages/sv2/detail/reconnect.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_custom_mining_job.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_custom_mining_job_error.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_custom_mining_job_success.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_extranonce_prefix.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_group_channel.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_new_prev_hash.cpp \
    ${srcdir}/../../test/messages/sv2/detail/set_target.cpp \
    ${srcdir}/../../test/messages/sv2/detail/setup_connection.cpp \
    ${srcdir}/../../test/messages/sv2/detail/setup_connection_error.cpp \
    ${srcdir}/../../test/messages/sv2/detail/setup_connection_success.cpp \
    ${srcdir}/../../test/messages/sv2/detail/submit_shares_error.cpp \
    ${srcdir}/../../test/messages/sv2/detail/submit_shares_extended.cpp \
    ${srcdir}/../../test/messages/sv2/detail/submit_shares_standard.cpp \
    ${srcdir}/../../test/messages/sv2/detail/submit_shares_success.cpp \
    ${srcdir}/../../test/messages/sv2/detail/update_channel.cpp \
    ${srcdir}/../../test/messages/sv2/detail/update_channel_error.cpp \
    ${srcdir}/../../test/net/acceptor.cpp \
    ${srcdir}/../../test/net/acceptor_sam.cpp \
    ${srcdir}/../../test/net/connector.cpp \
    ${srcdir}/../../test/net/connector_socks.cpp \
    ${srcdir}/../../test/net/deadline.cpp \
    ${srcdir}/../../test/net/hosts.cpp \
    ${srcdir}/../../test/net/proxy.cpp \
    ${srcdir}/../../test/net/socket.cpp \
    ${srcdir}/../../test/noise/certificate.cpp \
    ${srcdir}/../../test/noise/cipher.cpp \
    ${srcdir}/../../test/noise/context.cpp \
    ${srcdir}/../../test/noise/stream.cpp \
    ${srcdir}/../../test/noise/vectors.cpp \
    ${srcdir}/../../test/p2ps/cipher.cpp \
    ${srcdir}/../../test/p2ps/stream.cpp \
    ${srcdir}/../../test/protocols/protocol.cpp \
    ${srcdir}/../../test/protocols/protocol_address_in_209.cpp \
    ${srcdir}/../../test/protocols/protocol_address_in_70016.cpp \
    ${srcdir}/../../test/protocols/protocol_address_out_209.cpp \
    ${srcdir}/../../test/protocols/protocol_address_out_70016.cpp \
    ${srcdir}/../../test/protocols/protocol_alert_311.cpp \
    ${srcdir}/../../test/protocols/protocol_http.cpp \
    ${srcdir}/../../test/protocols/protocol_peer.cpp \
    ${srcdir}/../../test/protocols/protocol_ping_106.cpp \
    ${srcdir}/../../test/protocols/protocol_ping_60001.cpp \
    ${srcdir}/../../test/protocols/protocol_reject_70002.cpp \
    ${srcdir}/../../test/protocols/protocol_seed_209.cpp \
    ${srcdir}/../../test/protocols/protocol_seed_70016.cpp \
    ${srcdir}/../../test/protocols/protocol_version_106.cpp \
    ${srcdir}/../../test/protocols/protocol_version_70001.cpp \
    ${srcdir}/../../test/protocols/protocol_version_70002.cpp \
    ${srcdir}/../../test/protocols/protocol_version_70014.cpp \
    ${srcdir}/../../test/protocols/protocol_version_70016.cpp \
    ${srcdir}/../../test/sessions/session.cpp \
    ${srcdir}/../../test/sessions/session_html.cpp \
    ${srcdir}/../../test/sessions/session_inbound.cpp \
    ${srcdir}/../../test/sessions/session_manual.cpp \
    ${srcdir}/../../test/sessions/session_outbound.cpp \
    ${srcdir}/../../test/sessions/session_seed.cpp \
    ${srcdir}/../../test/sessions/session_server.cpp \
    ${srcdir}/../../test/sessions/session_udp.cpp \
    ${srcdir}/../../test/tls/client.cpp \
    ${srcdir}/../../test/tls/codec.cpp \
    ${srcdir}/../../test/tls/context.cpp \
    ${srcdir}/../../test/tls/record.cpp \
    ${srcdir}/../../test/tls/schedule.cpp \
    ${srcdir}/../../test/tls/server.cpp \
    ${srcdir}/../../test/tls/server_hello.cpp \
    ${srcdir}/../../test/tls/socket.cpp \
    ${srcdir}/../../test/tor/cell.cpp \
    ${srcdir}/../../test/tor/certificate.cpp \
    ${srcdir}/../../test/tor/link.cpp \
    ${srcdir}/../../test/ws/frame.cpp \
    ${srcdir}/../../test/ws/handshake.cpp \
    ${srcdir}/../../test/ws/reader.cpp \
    ${srcdir}/../../test/zmtp/cipher.cpp \
    ${srcdir}/../../test/zmtp/proxy.cpp \
    ${srcdir}/../../test/zmtp/role.cpp \
    ${srcdir}/../../test/zmtp/socket.cpp \
    ${srcdir}/../../test/zmtp/stream.cpp \
    ${srcdir}/../../test/zmtp/zmtp_setup_fixture.cpp

TESTS = test_runner.sh

endif WITH_TESTS
