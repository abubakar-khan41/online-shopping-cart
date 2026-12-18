# Build and run the C++ storefront in a container (used by Render and similar hosts)
FROM gcc:13 AS build
WORKDIR /app
COPY main.cpp httplib.h ./
# Link the C++ runtime statically so the small runtime image can run it
RUN g++ -std=c++17 -O2 main.cpp -o shop -pthread -static-libstdc++ -static-libgcc

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/shop ./shop
COPY public ./public
ENV PORT=8080
EXPOSE 8080
CMD ["./shop", "--web"]
