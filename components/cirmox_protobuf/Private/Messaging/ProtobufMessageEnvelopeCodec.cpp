// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/ProtobufMessageEnvelopeCodec.h>
#include <Cirmox/Serialization/ProtobufSerializer.h>

#include "MessageEnvelope.pb.h"

#include <cstring>
#include <pb_decode.h>
#include <pb_encode.h>

namespace Cirmox
{
    using MessageEnvelopeProto = Cirmox_Messaging_MessageEnvelope;

    namespace
    {
        struct FPayloadDecodeContext
        {
            std::span<const uint8_t> Payload;
            bool Found = false;
        };

        bool DecodePayload(pb_istream_t* Stream, const pb_field_t*, void** Arg)
        {
            auto& Context = *static_cast<FPayloadDecodeContext*>(*Arg);

            if (Context.Found) { return false; }

            Context.Payload = std::span<const uint8_t>(static_cast<const uint8_t*>(Stream->state), Stream->bytes_left);

            Context.Found = true;

            return pb_read(Stream, nullptr, Stream->bytes_left);
        }
    } // namespace

    FProtobufMessageEnvelopeCodec::FProtobufMessageEnvelopeCodec(FProtobufSerializer& Serializer, FMessageEnvelopeFactory& Factory) noexcept :
        Serializer(Serializer), Factory(Factory)
    {
    }

    TResult<FMessageEnvelope> FProtobufMessageEnvelopeCodec::Decode(std::span<const uint8_t> Buffer)
    {
        Cirmox_Messaging_MessageEnvelope Message = Cirmox_Messaging_MessageEnvelope_init_zero;

        FPayloadDecodeContext Context;

        Message.payload.funcs.decode = &DecodePayload;
        Message.payload.arg = &Context;

        auto Stream = pb_istream_from_buffer(Buffer.data(), Buffer.size());

        if (!pb_decode(&Stream, Cirmox_Messaging_MessageEnvelope_fields, &Message)) { return Err(EErrorCode::SerializationFailed); }

        const FMessageEnvelopeHeader Header{.Id = Message.id,
                                            .CorrelationId = Message.correlation_id,
                                            .TypeId = Message.type_id,
                                            .Source = Message.source,
                                            .Destination = Message.destination,
                                            .Kind = static_cast<EMessageKind>(Message.kind)};

        if (!Header.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        auto Payload = Serializer.Deserialize(Header.TypeId, Context.Payload.data(), Context.Payload.size());

        if (!Payload) { return Err(Payload.GetError()); }

        return Factory.Create(Header, std::move(Payload.GetValue()));
    }

    TResult<size_t> FProtobufMessageEnvelopeCodec::Encode(const FMessageEnvelope& Envelope, std::span<uint8_t> Buffer)
    {
        if (!Envelope.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        const auto& Header = Envelope.GetHeader();

        if (!Header.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        Cirmox_Messaging_MessageEnvelope Message = Cirmox_Messaging_MessageEnvelope_init_zero;

        Message.id = Header.Id;
        Message.correlation_id = Header.CorrelationId;
        Message.type_id = Header.TypeId;
        Message.source = Header.Source;
        Message.destination = Header.Destination;
        Message.kind = static_cast<Cirmox_Messaging_MessageKind>(Header.Kind);

        const auto PayloadResult = Serializer.Serialize(Header.TypeId, Envelope.GetPayload(), Buffer.data(), Buffer.size());

        if (!PayloadResult) { return Err(PayloadResult.GetError()); }

        const size_t PayloadSize = PayloadResult.GetValue();

        if (PayloadSize > Buffer.size()) { return Err(EErrorCode::SerializationFailed); }

        pb_ostream_t SizingStream = PB_OSTREAM_SIZING;

        if (!pb_encode(&SizingStream, Cirmox_Messaging_MessageEnvelope_fields, &Message) ||
            !pb_encode_tag(&SizingStream, PB_WT_STRING, Cirmox_Messaging_MessageEnvelope_payload_tag) || !pb_encode_varint(&SizingStream, PayloadSize))
        {
            return Err(EErrorCode::SerializationFailed);
        }

        const size_t HeaderSize = SizingStream.bytes_written;

        if (HeaderSize > Buffer.size() - PayloadSize) { return Err(EErrorCode::CapacityExceeded); }

        if (PayloadSize > 0) { std::memmove(Buffer.data() + HeaderSize, Buffer.data(), PayloadSize); }

        auto Stream = pb_ostream_from_buffer(Buffer.data(), HeaderSize);

        if (!pb_encode(&Stream, Cirmox_Messaging_MessageEnvelope_fields, &Message) ||
            !pb_encode_tag(&Stream, PB_WT_STRING, Cirmox_Messaging_MessageEnvelope_payload_tag) || !pb_encode_varint(&Stream, PayloadSize))
        {
            return Err(EErrorCode::SerializationFailed);
        }

        return Ok(HeaderSize + PayloadSize);
    }
}
